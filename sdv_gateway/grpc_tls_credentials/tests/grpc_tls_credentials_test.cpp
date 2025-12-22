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

#include "grpc_tls_credentials_manager.h"
#include "grpc_tls_credentials_test_certs.h"
#include "libsdvgatewayclient.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <gmock/gmock.h>
#include <grpcpp/grpcpp.h>
#include <gtest/gtest.h>

#include <grpc_tls_credentials_manager.h>

#include <algorithm>
#include <fstream>
#include <memory>
#include <vector>

using namespace testing;

namespace android::sdv::grpc_tls_credentials {
namespace test {

TEST(RootCertificateCache, verifySuccessForMatchingCert) {
    RootCertificateCache cache;

    cache.updateTrustStore(kRootCert0);

    EXPECT_TRUE(cache.verify(kLeafCert0).ok())
            << "Certificate signed with the root cert should be accepted";
}

TEST(RootCertificateCache, verifyFailedForNotmatchingCert) {
    RootCertificateCache cache;

    cache.updateTrustStore(kRootCert0);

    EXPECT_EQ(cache.verify(kLeafCert1).error_code(), grpc::StatusCode::UNAUTHENTICATED)
            << "Certificate signed with the root cert should be rejected";
}

TEST(RootCertificateCache, verifyFailedForNoCert) {
    RootCertificateCache cache;

    cache.updateTrustStore(kRootCert0);

    EXPECT_EQ(cache.verify(std::string_view()).error_code(), grpc::StatusCode::UNAUTHENTICATED)
            << "Certificate signed with the root cert should be rejected";
}

TEST(RootCertificateCache, updateTrustStore) {
    RootCertificateCache cache;
    cache.updateTrustStore(kRootCert0);

    cache.updateTrustStore(kRootCert1);

    EXPECT_EQ(cache.verify(kLeafCert0).error_code(),
              grpc::StatusCode::UNAUTHENTICATED)
            << "Certificate signed with the root cert should be rejected";
    EXPECT_TRUE(cache.verify(kLeafCert1).ok())
            << "Certificate signed with the root cert should be accepted";
}

class MockAuthContext : public grpc::AuthContext {
public:
    MOCK_METHOD(bool, IsPeerAuthenticated, (), (const, override));

    MOCK_METHOD(std::vector<grpc::string_ref>, GetPeerIdentity, (), (const, override));
    MOCK_METHOD(grpc::string, GetPeerIdentityPropertyName, (), (const, override));

    MOCK_METHOD(std::vector<grpc::string_ref>, FindPropertyValues, (const grpc::string& name),
                (const, override));

    MOCK_METHOD(grpc::AuthPropertyIterator, begin, (), (const, override));
    MOCK_METHOD(grpc::AuthPropertyIterator, end, (), (const, override));

    MOCK_METHOD(void, AddProperty, (const grpc::string& key, const grpc::string_ref& value),
                (override));
    MOCK_METHOD(bool, SetPeerIdentityPropertyName, (const grpc::string& name), (override));
};

class TestingClientAuthProcessor : public ClientAuthProcessor {
public:
    TestingClientAuthProcessor(ASDVGateway_Client* gatewayClient,
                               std::shared_ptr<RootCertificateCache> rootCertificateCache,
                               std::string_view serverUnitName) :
          ClientAuthProcessor(gatewayClient, rootCertificateCache, serverUnitName) {}

    MOCK_METHOD(ASDVGateway_StatusCode_t, verifyRpcClientAuthorization,
                (const char*, uint32_t, const char*, uint32_t, const char*, uint32_t,
                 ASDVGateway_Status_t*),
                (override));
};

namespace {
constexpr char kMockSan[] = "test.san";
constexpr char kMockUnitName[] = "test.self.unit/name";
constexpr char kMockFqin[] = "test.sdv.fqin";
constexpr char kFqinRequestHeader[] = "x-sdv-fqin";
}  // namespace

TEST(ClientAuthProcessor, processAcceptsForGoodRequest) {
    MockAuthContext mockContext;
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_PEM_CERT_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kLeafCert0}));
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_SAN_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kMockSan}));
    std::shared_ptr<RootCertificateCache> cache = std::make_shared<RootCertificateCache>();
    cache->updateTrustStore(kRootCert0);
    // client is not actually used in this unit test.
    TestingClientAuthProcessor authProcessor(nullptr, cache, kMockUnitName);
    EXPECT_CALL(authProcessor,
                verifyRpcClientAuthorization(StrEq(kMockSan), _, StrEq(kMockFqin), _,
                                             StrEq(kMockUnitName), _, _))
            .WillOnce(Return(ASDVGateway_StatusCode_OK));
    grpc::AuthMetadataProcessor::InputMetadata inputMetadata = {{kFqinRequestHeader, kMockFqin}};

    grpc::Status result =
            authProcessor.Process(inputMetadata, &mockContext, /*consumed_auth_metadata*/ nullptr,
                                  /*response_metadata*/ nullptr);
    EXPECT_TRUE(result.ok()) << "Expected to be ok, got " << result.error_message() << "/"
                             << result.error_details();
}

TEST(ClientAuthProcessor, processRejctedWithBadCertChain) {
    MockAuthContext mockContext;
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_PEM_CERT_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kLeafCert1}));
    std::shared_ptr<RootCertificateCache> cache = std::make_shared<RootCertificateCache>();
    cache->updateTrustStore(kRootCert0);
    // client is not actually used in this unit test.
    TestingClientAuthProcessor authProcessor(nullptr, cache, kMockUnitName);
    EXPECT_CALL(authProcessor, verifyRpcClientAuthorization(_, _, _, _, _, _, _)).Times(0);
    grpc::AuthMetadataProcessor::InputMetadata inputMetadata = {{kFqinRequestHeader, kMockFqin}};

    grpc::Status result =
            authProcessor.Process(inputMetadata, &mockContext, /*consumed_auth_metadata*/ nullptr,
                                  /*response_metadata*/ nullptr);

    EXPECT_EQ(result.error_code(), grpc::StatusCode::UNAUTHENTICATED)
            << "Expected to be UNAUTHENTICATED, got " << result.error_message() << "/"
            << result.error_details();
}

TEST(ClientAuthProcessor, processRejectedWithNoSan) {
    MockAuthContext mockContext;
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_PEM_CERT_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kLeafCert0}));
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_SAN_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{}));
    std::shared_ptr<RootCertificateCache> cache = std::make_shared<RootCertificateCache>();
    cache->updateTrustStore(kRootCert0);
    TestingClientAuthProcessor authProcessor(/*gatewayClient*/ nullptr, cache, kMockUnitName);
    EXPECT_CALL(authProcessor, verifyRpcClientAuthorization(_, _, _, _, _, _, _)).Times(0);
    grpc::AuthMetadataProcessor::InputMetadata inputMetadata = {{kFqinRequestHeader, kMockFqin}};

    grpc::Status result =
            authProcessor.Process(inputMetadata, &mockContext, /*consumed_auth_metadata*/ nullptr,
                                  /*response_metadata*/ nullptr);

    EXPECT_EQ(result.error_code(), grpc::StatusCode::PERMISSION_DENIED)
            << "Expected to be PERMISSION_DENIED, got " << result.error_message() << "/"
            << result.error_details();
}

TEST(ClientAuthProcessor, processRejectedWithNoFqinHeader) {
    MockAuthContext mockContext;
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_PEM_CERT_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kLeafCert0}));
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_SAN_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kMockSan}));
    std::shared_ptr<RootCertificateCache> cache = std::make_shared<RootCertificateCache>();
    cache->updateTrustStore(kRootCert0);
    // client is not actually used in this unit test.
    TestingClientAuthProcessor authProcessor(nullptr, cache, kMockUnitName);
    EXPECT_CALL(authProcessor, verifyRpcClientAuthorization(_, _, _, _, _, _, _)).Times(0);

    grpc::Status result = authProcessor.Process(/*input_metadata*/ {}, &mockContext,
                                                /*consumed_auth_metadata*/ nullptr,
                                                /*response_metadata*/ nullptr);

    EXPECT_EQ(result.error_code(), grpc::StatusCode::PERMISSION_DENIED)
            << "Expected to be PERMISSION_DENIED, got " << result.error_message() << "/"
            << result.error_details();
}

TEST(ClientAuthProcessor, processRejectedWithRejectedAcl) {
    MockAuthContext mockContext;
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_PEM_CERT_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kLeafCert0}));
    EXPECT_CALL(mockContext, FindPropertyValues(GRPC_X509_SAN_PROPERTY_NAME))
            .WillOnce(Return(std::vector<grpc::string_ref>{kMockSan}));
    std::shared_ptr<RootCertificateCache> cache = std::make_shared<RootCertificateCache>();
    cache->updateTrustStore(kRootCert0);
    // client is not actually used in this unit test.
    TestingClientAuthProcessor authProcessor(nullptr, cache, kMockUnitName);
    EXPECT_CALL(authProcessor,
                verifyRpcClientAuthorization(StrEq(kMockSan), _, StrEq(kMockFqin), _,
                                             StrEq(kMockUnitName), _, _))
            .WillOnce(Return(ASDVGateway_StatusCode_PERMISSION_DENIED));
    grpc::AuthMetadataProcessor::InputMetadata inputMetadata = {{kFqinRequestHeader, kMockFqin}};

    grpc::Status result =
            authProcessor.Process(inputMetadata, &mockContext, /*consumed_auth_metadata*/ nullptr,
                                  /*response_metadata*/ nullptr);

    EXPECT_EQ(result.error_code(), grpc::StatusCode::PERMISSION_DENIED)
            << "Expected to be PERMISSION_DENIED, got " << result.error_message() << "/"
            << result.error_details();
}

}  // namespace test
}  // namespace android::sdv::grpc_tls_credentials
