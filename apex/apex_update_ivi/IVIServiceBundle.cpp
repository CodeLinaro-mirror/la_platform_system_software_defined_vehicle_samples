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

#include "NativeSdvGatewayTestApp.h"
#include "libsdvgatewayclient.h"

#include <android-base/logging.h>
#include <android/binder_process.h>
#include <grpcpp/health_check_service_interface.h>

#include <sys/signalfd.h>

#include <csignal>
#include <iostream>

#include <rpc.grpc.pb.h>
#include <rpc.pb.h>

using android::sdv::samples::gateway::NativeSdvGatewayTestApp;
using com::android::sdv::sample::apex::provider::GetTirePressureResponse;
using com::android::sdv::sample::apex::provider::GetTireStatusRequest;
using com::android::sdv::sample::apex::provider::TireStatus;

// App created as a global variable for access from the signal handler.
std::unique_ptr<NativeSdvGatewayTestApp> gTestApp = nullptr;

// Calls the |GetTirePressure| RPC with the provided channel.
// |sdvFqinHeader| is used for a custom header required when connecting to RPC servers.
void callGetTirePressureRpc(std::shared_ptr<grpc::Channel> channel, std::string sdvFqinHeader) {
    if (channel == nullptr) {
        return;
    }

    auto sdvProviderGrpcStub = TireStatus::NewStub(channel);

    const GetTireStatusRequest emptyRequest;
    GetTirePressureResponse tirePressureResponse;
    grpc::ClientContext context;
    context.AddMetadata("x-sdv-fqin", sdvFqinHeader);
    grpc::Status status =
            sdvProviderGrpcStub->GetTirePressure(&context, emptyRequest, &tirePressureResponse);

    if (status.ok()) {
#if IVI_SERVICE_BUNDLE_APEX_UPDATE_VERSION == 1
        LOG(INFO) << "Received GetTirePressureResponse: " << tirePressureResponse.pressure();
#elif IVI_SERVICE_BUNDLE_APEX_UPDATE_VERSION == 2
        LOG(INFO) << "Received GetTirePressureResponse: " << tirePressureResponse.pressure()
                  << " and new field value: " << tirePressureResponse.new_res_field();
#else
#error IVI_SERVICE_BUNDLE_APEX_UPDATE_VERSION must be either 1 or 2
#endif
    } else {
        LOG(ERROR) << "Received GetTirePressureResponse errorCode: " << status.error_code()
                   << " and errorMessage: " << status.error_message();
    }
}

int main(int, char** argv) {
    // Output logs to stderr in addition to the default logger.
    android::base::InitLogging(argv,
                               android::base::TeeLogger(android::base::LogdLogger(),
                                                        &android::base::StderrLogger));

    int signalFd = -1;
    sigset_t signalMaskForExit;

    sigemptyset(&signalMaskForExit);
    sigaddset(&signalMaskForExit, SIGINT);
    sigaddset(&signalMaskForExit, SIGTERM);
    sigaddset(&signalMaskForExit, SIGHUP);

    if (sigprocmask(SIG_BLOCK, &signalMaskForExit, NULL) == -1) {
        LOG(ERROR) << "Failed to block signals for graceful stop.";
    }

    if ((signalFd = signalfd(-1, &signalMaskForExit, 0)) < 0) {
        LOG(ERROR) << "Failed to register signals for exit";
    }

    grpc::EnableDefaultHealthCheckService(true);

    // The SDV Gateway client requires the Binder thread pool to be started. The client creation
    // fails otherwise.
    ABinderProcess_setThreadPoolMaxThreadCount(1);
    ABinderProcess_startThreadPool();

    gTestApp = std::make_unique<NativeSdvGatewayTestApp>();
    ASDVGateway_InitCommsParams_t initParams{
            .packageName = "com.android.sdv.sample.ivi.service",
            .serviceBundleName = "IVIServiceBundle",
            .serviceInstanceName = "default",
    };
    gTestApp->initComms(initParams);

    // Subscribes to the unit type published from SDV and prints received data
    ASDVGateway_UnitType_t unitType{
            .sdvPackageName = "com.android.sdv.sample.apex.provider",
            .serviceBundleName = "Provider",
            .unitTypeName = "TirePressure",
    };
    gTestApp->fetchServiceUnitChanges(unitType);
    gTestApp->listenForServiceUnitChanges(unitType);

    // Connects to a specific gRPC service unit on SDV
    ASDVGateway_FindRpcServerByNameParams_t rpcParams{
            .packageName = "com.android.sdv.sample.apex.provider",
            .serviceBundleName = "Provider",
            .serviceUnitName = "com-android-sdv-sample-apex-provider-tire-status",
    };
    auto gRpcChannel = gTestApp->connectToGrpcServer(rpcParams);
    long initialBackoff = 100;
    int maxRetries = 10;
    int attempt = 0;
    while (gRpcChannel == nullptr && attempt < maxRetries) {
        // This is most likely a transient condition, which can be corrected by retrying
        // with a backoff.
        long backoff = initialBackoff * std::pow(2, attempt++);
        LOG(WARNING) << "Retrying in " << backoff << " milliseconds...";
        std::this_thread::sleep_for(std::chrono::milliseconds(backoff));
        gRpcChannel = gTestApp->connectToGrpcServer(rpcParams);
    }
    callGetTirePressureRpc(gRpcChannel, gTestApp->getSdvFqinHeader());

    signalfd_siginfo signalFdInfo;
    while (true) {
        if (read(signalFd, &signalFdInfo, sizeof(signalFdInfo)) != sizeof(signalFdInfo)) {
            LOG(ERROR) << "Failed to read from signal fd, will exit after 30s";
            sleep(30);
            break;
        }

        if (signalFdInfo.ssi_signo == SIGINT || signalFdInfo.ssi_signo == SIGTERM ||
            signalFdInfo.ssi_signo == SIGHUP) {
            LOG(INFO) << "Exit signal received.";
            break;
        }
    }

    gTestApp->shutdown();
    gTestApp.reset();
    LOG(INFO) << "Graceful shutdown complete";

    return 0;
}
