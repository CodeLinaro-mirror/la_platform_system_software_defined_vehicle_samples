// Copyright 2024 Google LLC

#pragma once

#include "libsdvgatewayclient.h"

#include <grpcpp/grpcpp.h>
#include <grpcpp/security/credentials.h>
#include <grpcpp/security/server_credentials.h>
#include <grpcpp/security/tls_certificate_verifier.h>
#include <openssl/base.h>
#include <openssl/base64.h>
#include <openssl/obj_mac.h>
#include <openssl/pem.h>
#include <openssl/pki/verify.h>
#include <openssl/x509.h>

#include <memory>
#include <string>

namespace android::sdv::grpc_tls_credentials {

class RootCertificateCache {
public:
    /**
     * Verifies the given pemFullChain against the trusted root certificates.
     */
    grpc::Status verify(std::string_view pemFullChain);

    /**
     * Updates the trusted root certificates of the root certificate store.
     */
    void updateTrustStore(const std::string& rootCerts);

private:
    grpc::Status verifyCertificateChain(bssl::UniquePtr<STACK_OF(X509)> chain);

    std::mutex mTrustStoreMutex;
    bssl::UniquePtr<X509_STORE> mTrustStore;
};

/**
 * ClientAuthProcessor is used by the gRPC server for authn/authz of the incoming clients.
 *
 * It is expected to be passed to TlsServerCredentials via
 * TlsServerCredentials::SetAuthMetadataProcessor.
 */
class ClientAuthProcessor : public grpc::AuthMetadataProcessor {
public:
    ClientAuthProcessor(ASDVGateway_Client* gatewayClient,
                        std::shared_ptr<RootCertificateCache> rootCertificateCache,
                        std::string_view serverUnitName) :
          mGatewayClient(gatewayClient),
          mRootCertCache(std::move(rootCertificateCache)),
          mUnitName(serverUnitName) {}
    ~ClientAuthProcessor() = default;

    grpc::Status Process(const grpc::AuthMetadataProcessor::InputMetadata& requestHeaders,
                         grpc::AuthContext* authContext,
                         grpc::AuthMetadataProcessor::OutputMetadata*,
                         grpc::AuthMetadataProcessor::OutputMetadata*) override;

protected:
    // A help function that the unit test code can override for mock implementation.
    virtual ASDVGateway_StatusCode_t verifyRpcClientAuthorization(
            const char* clientSan, uint32_t clientSanSize, const char* clientFqinHeader,
            uint32_t clientFqinHeaderSize, const char* serviceUnitName,
            uint32_t serviceUnitNameSize, ASDVGateway_Status_t* outStatus) {
        return ASDVGateway_Client_verifyRpcClientAuthorization(mGatewayClient, clientSan,
                                                               clientSanSize, clientFqinHeader,
                                                               clientFqinHeaderSize,
                                                               serviceUnitName, serviceUnitNameSize,
                                                               outStatus);
    }

private:
    ASDVGateway_Client* mGatewayClient;
    std::shared_ptr<RootCertificateCache> mRootCertCache;
    std::string mUnitName;

    constexpr static char kFqinHeaderKey[] = "x-sdv-fqin";
};

class IssuerCommonNameVerifier : public grpc::experimental::ExternalCertificateVerifier {
public:
    explicit IssuerCommonNameVerifier(const std::string& expectedIssuer);

    virtual bool Verify(grpc::experimental::TlsCustomVerificationCheckRequest* request,
                        std::function<void(grpc::Status)> callback,
                        grpc::Status* sync_status) override;

    virtual void Cancel(grpc::experimental::TlsCustomVerificationCheckRequest* request) override;

    virtual ~IssuerCommonNameVerifier() = default;

private:
    std::string mExpectedIssuerValue;
};

}  // namespace android::sdv::grpc_tls_credentials
