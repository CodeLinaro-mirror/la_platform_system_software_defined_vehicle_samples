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

#pragma once

namespace android::sdv::grpc_tls_credentials {
namespace test {

constexpr char kRootCert0[] = "-----BEGIN CERTIFICATE-----\n"
                              "MIIBkTCCATegAwIBAgIBADAKBggqhkjOPQQDAjAnMSUwIwYDVQQDDBxlcG1qMGVp\n"
                              "M2NscDc4Z2JsZWhrNnVzajllaHNnMCIYDzE5NzAwMTAxMDAwMDAwWhgPOTk5OTEy\n"
                              "MzEyMzU5NTlaMCcxJTAjBgNVBAMMHGVwbWowZWkzY2xwNzhnYmxlaGs2dXNqOWVo\n"
                              "c2cwWTATBgcqhkjOPQIBBggqhkjOPQMBBwNCAATJ2TGa68VmFxXHVbq47cAoFp6m\n"
                              "uxvz+Ykz+SHB2BF0YhnQ56ftyd8FJ+eh7AoaMcOzl+EFjfFWbzDi6NLMQCA1o1Aw\n"
                              "TjALBgNVHQ8EBAMCAgQwPwYDVR0RBDgwNoI0aDNpOTlyOXJhOXFsMDUwcGRjNmc4\n"
                              "djhhOTJqMDhmNjB1dTZ0MzZpZW1kdnZ2dTJ0ODMyZzAKBggqhkjOPQQDAgNIADBF\n"
                              "AiBIP7gGwM8wSmeYe5gsPwgJX/W71semEHX/99O/6tfDKQIhANl83eCCalND/GJA\n"
                              "j+idI+17xzlXwZxmgqOayuJCdny9\n"
                              "-----END CERTIFICATE-----";

constexpr char kRootCert1[] = "-----BEGIN CERTIFICATE-----\n"
                              "MIIBkTCCATegAwIBAgIBADAKBggqhkjOPQQDAjAnMSUwIwYDVQQDDBxlcG1qMmVp\n"
                              "M2NscDc4Z2JsZWhrNnVzajllaHNnMCIYDzE5NzAwMTAxMDAwMDAwWhgPOTk5OTEy\n"
                              "MzEyMzU5NTlaMCcxJTAjBgNVBAMMHGVwbWoyZWkzY2xwNzhnYmxlaGs2dXNqOWVo\n"
                              "c2cwWTATBgcqhkjOPQIBBggqhkjOPQMBBwNCAARQUsuKSKoPOTreUfdhV4UBNduk\n"
                              "QWdVjCpfUeNvLTZr0D5tttPdHzJ1tb5V3H/KSTLkMdoW9fDIOWvan+hXOOJvo1Aw\n"
                              "TjALBgNVHQ8EBAMCAgQwPwYDVR0RBDgwNoI0ZTEwcWM1YzVzbjM0NWI3ZHZoZmw1\n"
                              "dXQzdmxrbmY0bW5iZnY3bGFqdm5qOXB2Z25xMHZ0MDAKBggqhkjOPQQDAgNIADBF\n"
                              "AiB6RsZpILQTB84gbx8LZPzYC8MQ1VnEllPKPgYTvLaxkgIhAP/K0v/iSQSzkl7I\n"
                              "lRCBSPresd3aabNrIIQf9yBnm68e\n"
                              "-----END CERTIFICATE-----";

constexpr char kLeafCert0[] = "-----BEGIN CERTIFICATE-----\n"
                              "MIIBjTCCATOgAwIBAgIBADAKBggqhkjOPQQDAjAnMSUwIwYDVQQDDBxlcG1qMGVp\n"
                              "M2NscDc4Z2JsZWhrNnVzajllaHNnMCIYDzE5NzAwMTAxMDAwMDAwWhgPOTk5OTEy\n"
                              "MzEyMzU5NTlaMCMxITAfBgNVBAMMGDhwZ21tcGFqZWxoNmtwYjNlaDc2MnJiNTBZ\n"
                              "MBMGByqGSM49AgEGCCqGSM49AwEHA0IABBaXkefzA9uU2jZMtsCptTcebo/croNe\n"
                              "uXGRo9nS9FTQgCl/umtIaZuzCA42fuaQPjld969jsR85s6X7N/4OrgujUDBOMAsG\n"
                              "A1UdDwQEAwIHgDA/BgNVHREEODA2gjR2YzFpMHNudTVtOWlzNDhyODJiZGZsdTJp\n"
                              "cWc0Zzczcjh1bzk4YmZsdWhpcDF1MTAzZ2pnMAoGCCqGSM49BAMCA0gAMEUCIQCU\n"
                              "0M/hpNkZ6NE/Hi8pIQ3RbuV7zsVk1CrHajOCbywubgIgGni4OoweDPPho/dGcqZA\n"
                              "i+eFeKPbUpifyv9t3olovck=\n"
                              "-----END CERTIFICATE-----";
constexpr char kLeafCert0San[] = "vc1i0snu5m9is48r82bdflu2iqg4g73r8uo98bfluhip1u103gjg";

constexpr char kLeafCert1[] = "-----BEGIN CERTIFICATE-----\n"
                              "MIIBjTCCATOgAwIBAgIBADAKBggqhkjOPQQDAjAnMSUwIwYDVQQDDBxlcG1qMmVp\n"
                              "M2NscDc4Z2JsZWhrNnVzajllaHNnMCIYDzE5NzAwMTAxMDAwMDAwWhgPOTk5OTEy\n"
                              "MzEyMzU5NTlaMCMxITAfBgNVBAMMGDhwZ21tcGFqZWxoNmtwYjNlaDc2MnJiNTBZ\n"
                              "MBMGByqGSM49AgEGCCqGSM49AwEHA0IABDBIU+Joi7XAXpJ6iNXWats2HnMJZWJ5\n"
                              "eHgS36hOwFmwoIUzklXbmBNNlGkWbWuz2JkFR3EYqgHiadDEnIEEizWjUDBOMAsG\n"
                              "A1UdDwQEAwIHgDA/BgNVHREEODA2gjRraGRlMzBrMnY0ZnFsMGpndXJza2tuaHB1\n"
                              "dGhtMGFrOG5odGc0bjdhNzI2OTFocTVxOTAwMAoGCCqGSM49BAMCA0gAMEUCICKf\n"
                              "ciawSQnDrRTSNFqSNJhxerxML+uGhISBdZapeWXhAiEAlqoFsDWed9HEXEE4qih0\n"
                              "xX35qCmv+268WH8GDQxF/pA=\n"
                              "-----END CERTIFICATE-----";
constexpr char kLeafCert1San[] = "vc1i0snu5m9is48r82bdflu2iqg4g73r8uo98bfluhip1u103gjg";

}  // namespace test
}  // namespace android::sdv::grpc_tls_credentials