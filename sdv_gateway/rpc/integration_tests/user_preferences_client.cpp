/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <aidl/google/sdv/ca/BnAuthoritiesListener.h>
#include <aidl/google/sdv/ca/ICertificateAuthority.h>
#include <aidl/google/sdv/identity/IIdentityAgent.h>
#include <aidl/google/sdv/rpc/IRpcAgent.h>
#include <aidl/google/sdv/service_discovery/discovery/IServiceDiscoveryAgent.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <grpcpp/grpcpp.h>
#include <openssl/ec.h>
#include <openssl/evp.h>
#include <openssl/nid.h>
#include <openssl/pem.h>
#include <openssl/x509v3.h>
#include <sdv/logging.h>

#include <chrono>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

#include <user_preferences_admin_service.grpc.pb.h>

using ::aidl::google::sdv::ca::BnAuthoritiesListener;
using ::aidl::google::sdv::ca::ICertificateAuthority;
using ::aidl::google::sdv::rpc::IRpcAgent;
using ::bssl::UniquePtr;
using grpc::Channel;
using grpc::ClientContext;
using grpc::Status;
using ::ndk::SpAIBinder;

using IdentityAgent = ::aidl::google::sdv::identity::IIdentityAgent;
using ServiceDiscoveryAgent =
        ::aidl::google::sdv::service_discovery::discovery::IServiceDiscoveryAgent;
using ServiceFqin = ::aidl::google::sdv::identity::ServiceFqin;
using ServiceIdentity = ::aidl::google::sdv::identity::ServiceIdentity;
using ServiceUnitDefinition =
        ::aidl::google::sdv::service_discovery::discovery::ServiceUnitDefinition;
using UnitNameParameters = ::aidl::google::sdv::service_discovery::discovery::UnitNameParameters;

namespace com::android::sdv::user_preferences::grpc_client {

namespace {

template <typename ServiceType>
std::shared_ptr<ServiceType> waitForService() {
    std::string serviceName = ServiceType::descriptor;
    serviceName += "/default";
    SpAIBinder serviceBinder(AServiceManager_waitForService(serviceName.data()));
    auto service = ServiceType::fromBinder(serviceBinder);
    CHECK(service != nullptr) << "Can't fetch service " << serviceName;
    return service;
}

}  // namespace

namespace {

std::string Sha256(const uint8_t* inputBytes, size_t inputBytesCount) {
    std::array<uint8_t, SHA256_DIGEST_LENGTH> result;
    SHA256_CTX sha256;
    SHA256_Init(&sha256);
    SHA256_Update(&sha256, inputBytes, inputBytesCount);
    SHA256_Final(result.data(), &sha256);
    return {result.begin(), result.end()};
}

std::string Base32DnsSec(const std::string& input) {
    // The alphabet is the same as one used in Rust.
    // https://doc.servo.org/data_encoding/constant.BASE32_DNSSEC.html
    const std::string alphabet = "0123456789abcdefghijklmnopqrstuv";

    std::string result;
    int bits_left = 0;
    uint32_t buffer = 0;

    for (char c : input) {
        buffer = (buffer << 8) | static_cast<uint8_t>(c);
        bits_left += 8;

        while (bits_left >= 5) {
            int i = (buffer >> (bits_left - 5)) & 31;
            result += alphabet[i];
            bits_left -= 5;
        }
    }

    if (bits_left > 0) {
        int i = (buffer << (5 - bits_left)) & 31;
        result += alphabet[i];
    }

    return result;
}

}  // namespace

std::string FqinAsDns(const ::aidl::google::sdv::identity::ServiceFqin& input) {
    std::string service_fqin = input.sdvVmName + ":" + input.sdvPackageName + "." +
            input.serviceBundleName + "/" + input.serviceInstanceName;
    auto digest =
            Sha256(reinterpret_cast<const uint8_t*>(service_fqin.data()), service_fqin.size());
    return Base32DnsSec(digest);
}

// This class handles the creation and management of the Binder interface, allowing other
// processes to interact with the service.
class SampleBinderData {
public:
    SampleBinderData() {
        mBinder = AIBinder_new(SampleBinderData::kClass, static_cast<void*>(this));
    }

    SampleBinderData(const SampleBinderData&) = delete;
    SampleBinderData& operator=(SampleBinderData&) = delete;

    static const std::string kClassDescriptor;
    static const AIBinder_Class* kClass;

    static AIBinder* GetProcessAIBinder() { return Inst().mBinder; }
    static void* OnCreate(void* args) { return args; }
    static void OnDestroy(void* /*userData*/) { /* no need to delete */ }

    static binder_status_t OnTransact(AIBinder* /*binder*/, transaction_code_t /*code*/,
                                      const AParcel* /*in*/, AParcel* /*out*/) {
        return STATUS_OK;
    }

private:
    AIBinder* mBinder = nullptr;

    static SampleBinderData& Inst() {
        static SampleBinderData inst;
        return inst;
    }
};

const std::string SampleBinderData::kClassDescriptor =
        "com.android.sdv.user_preferences.UserPreferencesAdminServiceClient";  // kPackageName + "."
                                                                               // + kServiceName;
const AIBinder_Class* SampleBinderData::kClass =
        AIBinder_Class_define(SampleBinderData::kClassDescriptor.c_str(),
                              SampleBinderData::OnCreate, SampleBinderData::OnDestroy,
                              SampleBinderData::OnTransact);

// Wrapper class that holds the gRPC UserPreferences client stub.
class UserPreferencesClient {
public:
    UserPreferencesClient(std::shared_ptr<Channel> channel, const ServiceFqin& fqin) :
          mStub(UserPreferencesAdminService::NewStub(channel)), mFqin(fqin) {}

    bool CreateUser(User user) {
        CreateUserRequest request;
        *request.mutable_user() = user;
        CreateUserResponse response;
        ClientContext context;
        AddFqinMetadata(context);
        Status status = mStub->CreateUser(&context, request, &response);

        if (status.ok()) {
            return true;
        } else {
            LOG(ERROR) << "Create user failed with " << status.error_code() << ": "
                       << status.error_message();
            return false;
        }
    }

    bool DeleteUser(int user_id) {
        DeleteUserRequest request;
        request.set_user_id(user_id);
        DeleteUserResponse response;
        ClientContext context;
        AddFqinMetadata(context);
        Status status = mStub->DeleteUser(&context, request, &response);

        if (status.ok()) {
            return true;
        } else {
            LOG(ERROR) << "Delete user failed with " << status.error_code() << ": "
                       << status.error_message();
            return false;
        }
    }

private:
    void AddFqinMetadata(ClientContext& context) {
        context.AddMetadata("x-sdv-fqin",
                            mFqin.sdvVmName + ":" + mFqin.sdvPackageName + "." +
                                    mFqin.serviceBundleName + "/" + mFqin.serviceInstanceName);
    }

    std::unique_ptr<UserPreferencesAdminService::Stub> mStub;
    ServiceFqin mFqin;
};

ServiceIdentity CreateIdentity() {
    const auto identityAgent = waitForService<IdentityAgent>();

    const ServiceFqin fqin = {
            "",  // sdvVmName (gets later recomputed by Identity Service)
            "com.android.sdv.user_preferences",   // sdvPackageName
            "UserPreferencesAdminServiceClient",  // serviceBundleName
            "default",                            // serviceInstanceName
    };

    // Create identity with Service Discovery.
    ServiceIdentity serviceIdentity;
    ndk::SpAIBinder linkToDeath(SampleBinderData::GetProcessAIBinder());
    const auto identityCreationStatus =
            identityAgent->createIdentity({"UP-GRPC-CLIENT-0123456789"}, fqin, linkToDeath,
                                          &serviceIdentity);
    CHECK(identityCreationStatus.isOk())
            << "Service discovery failed to create an identity for service "
            << fqin.serviceBundleName;
    return serviceIdentity;
}

ServiceUnitDefinition GetAdminServiceUnitDefinition() {
    const auto serviceDiscoveryAgent = waitForService<ServiceDiscoveryAgent>();

    UnitNameParameters unitNameParameters = {
            std::nullopt,  // sdvVmName (if omitted, service units from any vm can be returned by
                           // the Service Discovery Agent)
            "com.sdv.oem.user_preferences",                                     // packageName
            "UserPreferencesServiceBundle",                                     // serviceBundleName
            "com-android-sdv-user-preferences-user-preferences-admin-service",  // serviceUnitName
    };

    std::vector<ServiceUnitDefinition> serviceUnitDefinitions;

    const int maxRetries = 3;
    int retryCount = 0;
    int retryDelayMs = 1000;

    while (retryCount <= maxRetries) {
        serviceDiscoveryAgent->listServiceUnitsByName(unitNameParameters, &serviceUnitDefinitions);

        if (serviceUnitDefinitions.size() >= 1) {
            // Found the service
            return serviceUnitDefinitions[0];
        }
        if (retryCount < maxRetries) {
            LOG(INFO) << "UP Admin Service not found, retrying in " << retryDelayMs << "ms";
            std::this_thread::sleep_for(std::chrono::milliseconds(retryDelayMs));
            // Exponential backoff
            retryDelayMs *= 2;
        }
        retryCount++;
    }

    // If we get here, we've exhausted retries
    LOG(FATAL) << "Couldn't find any services to connect to after multiple retries";
    return serviceUnitDefinitions[0];
}

std::string GetServerAddress(const ServiceUnitDefinition& serviceUnitDefinition) {
    const auto rpcAgent = waitForService<IRpcAgent>();
    std::string address;
    const auto result =
            rpcAgent->getAddressConnection(serviceUnitDefinition.identity.sid,
                                           serviceUnitDefinition.serviceUnitName, &address);
    CHECK(result.isOk())
            << "RpcAgent failed to get the server address for UserPreferencesAdminService";

    LOG(INFO) << "gRPC sample UserPreferences client discovered UserPreferences service with "
                 "address: "
              << address;
    return address;
}

// Generates an OpenSSL key pair containing an EC private key.
// The private key uses the P256 curve and can be used to generate a PEM containing
// the public key and a certificate signing request.
UniquePtr<EVP_PKEY> BuildEcPrivateKey() {
    int nid = NID_X9_62_prime256v1;
    UniquePtr<EC_KEY> ecKey(EC_KEY_new_by_curve_name(nid));
    CHECK(ecKey) << "Failed to crate EC key";

    CHECK(EC_KEY_generate_key(ecKey.get())) << "Failed to generate EC key";

    UniquePtr<EVP_PKEY> pkey(EVP_PKEY_new());
    CHECK(pkey) << "Failed to create pkey";

    CHECK(EVP_PKEY_assign_EC_KEY(pkey.get(), ecKey.release())) << "Failed to make key pair";
    return pkey;
}

std::string PrivateKeyToPem(const UniquePtr<EVP_PKEY>& pkey) {
    UniquePtr<BIO> tempMemoryBio(BIO_new(BIO_s_mem()));
    CHECK(tempMemoryBio) << "Failed to allocate temp mem BIO for EVP_PKEY";

    CHECK(PEM_write_bio_PrivateKey(tempMemoryBio.get(), pkey.get(), nullptr, nullptr, 0, nullptr,
                                   nullptr))
            << "Failed to write EVP_PKEY to BIO";

    const char* buffer = nullptr;
    size_t len;
    CHECK(BIO_mem_contents(tempMemoryBio.get(), reinterpret_cast<const uint8_t**>(&buffer), &len))
            << "Failed to get BIO mem content of EVP_PKEY";

    return {buffer, len};
}

// Create CSR using provided key and SAN.
UniquePtr<X509_REQ> CreateCertificateSigningRequest(const UniquePtr<EVP_PKEY>& pkey,
                                                    const std::string& subjectAlternativeName) {
    UniquePtr<X509_REQ> csr(X509_REQ_new());
    CHECK(csr) << "Failed to allocate new X509_REQ";

    CHECK(X509_REQ_set_pubkey(csr.get(), pkey.get())) << "Failed to set X509_REQ public key";

    X509V3_CTX x509v3Ctx;
    memset(&x509v3Ctx, 0, sizeof(x509v3Ctx));
    X509V3_set_ctx(&x509v3Ctx, nullptr, nullptr, csr.get(), nullptr, 0);

    bssl::UniquePtr<ASN1_STRING> sanValueAsn1(ASN1_STRING_type_new(V_ASN1_IA5STRING));
    CHECK(sanValueAsn1) << "Failed to create ASN1 string for SAN";
    ASN1_STRING_set(sanValueAsn1.get(), subjectAlternativeName.data(),
                    subjectAlternativeName.length());

    bssl::UniquePtr<GENERAL_NAME> sanGenName(GENERAL_NAME_new());
    CHECK(sanGenName) << "Failed to create GeneralName for SAN";
    sanGenName->type = GEN_DNS;
    sanGenName->d.dNSName = sanValueAsn1.release();

    UniquePtr<STACK_OF(GENERAL_NAME)> sanStack(sk_GENERAL_NAME_new_null());
    CHECK(sanStack) << "Failed to create GeneralName stack for SAN";
    sk_GENERAL_NAME_push(sanStack.get(), sanGenName.release());

    UniquePtr<X509_EXTENSION> sanExt(X509V3_EXT_i2d(NID_subject_alt_name, false, sanStack.get()));
    CHECK(sanExt) << "Failed to create X509v3 extension";

    UniquePtr<STACK_OF(X509_EXTENSION)> extStack(sk_X509_EXTENSION_new_null());
    CHECK(extStack) << "Failed to create X509v3 extension stack";
    sk_X509_EXTENSION_push(extStack.get(), sanExt.release());

    CHECK(X509_REQ_add_extensions(csr.get(), extStack.get()))
            << "Failed to add extensions to X509_REQ";

    X509_REQ_sign(csr.get(), pkey.get(), EVP_sha256());
    return csr;
}

std::string CertificateSigningRequestToPem(const UniquePtr<X509_REQ>& request) {
    UniquePtr<BIO> tempMemoryBio(BIO_new(BIO_s_mem()));
    CHECK(tempMemoryBio) << "Failed to allocate temp mem BIO for X509_REQ";

    CHECK(PEM_write_bio_X509_REQ(tempMemoryBio.get(), request.get()))
            << "Failed to write X509_REQ to BIO";

    const char* buffer = nullptr;
    size_t len;
    CHECK(BIO_mem_contents(tempMemoryBio.get(), reinterpret_cast<const uint8_t**>(&buffer), &len))
            << "Failed to get BIO mem content of X509_REQ";

    return {buffer, len};
}

class AuthoritiesListenerImpl : public BnAuthoritiesListener {
public:
    AuthoritiesListenerImpl() = default;
    ~AuthoritiesListenerImpl() = default;

    ndk::ScopedAStatus onAuthoritiesChanged(const std::string& authorities) override {
        std::unique_lock guard(mMutex);
        mAuthorities = authorities;
        guard.unlock();
        mCv.notify_all();
        return ndk::ScopedAStatus::ok();
    }

    template <typename Duration>
    std::optional<std::string> getAuthoritiesWithin(Duration timeout) {
        std::unique_lock guard(mMutex);
        mCv.wait_for(guard, timeout, [this]() { return mAuthorities.has_value(); });
        return mAuthorities;
    }

private:
    std::mutex mMutex;
    std::condition_variable mCv;
    std::optional<std::string> mAuthorities;
};

class CertificateProvider {
public:
    CertificateProvider(const ServiceFqin& fqin) {
        const auto certificateAuthority = waitForService<ICertificateAuthority>();
        auto result = certificateAuthority->isEnabled(&mIsTlsEnabled);
        CHECK(result.isOk()) << "CertificateAuthority failed to retrieve the enabled state";
        if (!mIsTlsEnabled) {
            LOG(INFO) << "TLS is disabled by Certificate Authority, not using RPC credentials";
            return;
        }

        LOG(INFO) << "TLS is enabled by Certificate Authority, using RPC credentials";
        auto pkey = BuildEcPrivateKey();
        mPrivateKeyPem = PrivateKeyToPem(pkey);
        LOG(INFO) << "Private key set to : " << mPrivateKeyPem;

        std::string saName = FqinAsDns(fqin);
        auto csr = CreateCertificateSigningRequest(pkey, saName);
        auto csrPem = CertificateSigningRequestToPem(csr);

        std::string certificateChainPem;
        result = certificateAuthority->requestCertification(csrPem, &certificateChainPem);
        CHECK(result.isOk()) << "Certificate request to CertificateAuthority failed";
        mCertificateChainPem = std::move(certificateChainPem);
        LOG(INFO) << "Certificate chain set to : " << mCertificateChainPem;

        mAuthoritiesListener = ndk::SharedRefBase::make<AuthoritiesListenerImpl>();
        certificateAuthority->addAuthoritiesListener(mAuthoritiesListener);
        auto certs = mAuthoritiesListener->getAuthoritiesWithin(std::chrono::seconds(5));
        CHECK(certs.has_value()) << "Failed to fetch root certificates from Certificate Authority";
        mTrustedCertsPem = *certs;
        LOG(INFO) << "Root certs are set to: " << mTrustedCertsPem;
        result = certificateAuthority->removeAuthoritiesListener(mAuthoritiesListener);
        CHECK(result.isOk()) << "Failed to remove AuthoritiesListener";
    }

    std::shared_ptr<grpc::ChannelCredentials> GetRpcCredentials() {
        if (!mIsTlsEnabled) {
            return nullptr;
        }
        std::vector<grpc::experimental::IdentityKeyCertPair> key_cert_pairs{{
                .private_key = mPrivateKeyPem,
                .certificate_chain = mCertificateChainPem,
        }};

        auto certificate_provider = std::make_shared<
                grpc::experimental::StaticDataCertificateProvider>(mTrustedCertsPem,
                                                                   key_cert_pairs);
        grpc::experimental::TlsChannelCredentialsOptions options;
        options.set_certificate_provider(certificate_provider);
        options.set_verify_server_certs(true);
        // These options are needed to prevent the TLS Security connector from
        // searching for root and server certs on the device.
        options.watch_identity_key_cert_pairs();
        options.watch_root_certs();

        return grpc::experimental::TlsCredentials(options);
    }

private:
    bool mIsTlsEnabled = false;
    std::string mPrivateKeyPem;
    std::string mCertificateChainPem;
    std::string mTrustedCertsPem;
    std::shared_ptr<AuthoritiesListenerImpl> mAuthoritiesListener;
};

}  // namespace com::android::sdv::user_preferences::grpc_client

int main() {
    using namespace com::android::sdv::user_preferences;
    using namespace com::android::sdv::user_preferences::grpc_client;

    LOG(INFO) << "gRPC sample UP client starting ...";

    // Start up the thread pool first as it's needed to get root certs via listener.
    ABinderProcess_setThreadPoolMaxThreadCount(1);
    ABinderProcess_startThreadPool();

    auto identity = CreateIdentity();
    auto serviceUnitDefinition = GetAdminServiceUnitDefinition();
    auto address = GetServerAddress(serviceUnitDefinition);

    // Create gRPC channel to connect to the discovered service's address and port.
    // Whether TLS/insecure connection is used is defined by the CertificateAuthority.
    CertificateProvider certificateProvider(identity.name);
    std::shared_ptr<grpc::ChannelCredentials> credentials = certificateProvider.GetRpcCredentials();
    std::shared_ptr<grpc::Channel> channel = nullptr;
    if (!credentials) {
        channel = grpc::CreateChannel(address, grpc::InsecureChannelCredentials());
    } else {
        grpc::ChannelArguments args;
        std::string targetName = FqinAsDns(serviceUnitDefinition.identity.name);
        args.SetSslTargetNameOverride(targetName);

        LOG(INFO) << "Connect to this instance of user preference: "
                  << serviceUnitDefinition.identity.name.sdvVmName << " "
                  << serviceUnitDefinition.identity.name.sdvPackageName << " "
                  << serviceUnitDefinition.identity.name.serviceBundleName << " "
                  << serviceUnitDefinition.identity.name.serviceInstanceName
                  << " with base32 DNS name " << targetName;
        channel = grpc::CreateCustomChannel(address, credentials, args);
    }

    UserPreferencesClient client(channel, identity.name);
    User user;
    int userId = 1;
    user.set_id(userId);
    user.set_flags(User::DRIVER);
    if (client.CreateUser(user)) {
        LOG(INFO) << "User created successfully";

        if (client.DeleteUser(userId)) {
            LOG(INFO) << "User deleted successfully";
        }
    }

    return 0;
}
