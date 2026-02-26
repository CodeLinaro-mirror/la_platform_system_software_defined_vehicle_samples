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

#include <android-base/logging.h>
#include <android/binder_process.h>
#include <grpcpp/health_check_service_interface.h>

#include <sys/signalfd.h>

#include <csignal>
#include <iostream>

#include <sunroof.grpc.pb.h>

using com::android::sdv::samples::gateway::cluster::Cluster;
using com::android::sdv::samples::gateway::cluster::DrivingStateResponse;
using com::android::sdv::samples::gateway::sunroof::Sunroof;
using com::android::sdv::samples::gateway::sunroof::SunroofState;
using com::android::sdv::samples::gateway::sunroof::SunroofStateResponse;
using google::protobuf::Empty;

using namespace android::sdv::samples::gateway;
using namespace std::string_view_literals;

// App created as a global variable for access from the signal handler.
std::unique_ptr<NativeSdvGatewayTestApp> gTestApp = nullptr;

/// Implementation of the gRPC Sunroof service that will be started as an RPC server.
class SunroofServiceImpl final : public Sunroof::Service {
public:
    grpc::Status GetSunroofState(grpc::ServerContext*, const Empty*,
                                 SunroofStateResponse* response) override {
        // Cycle through the Sunroof states to return different values each time.
        std::lock_guard g(mCurrentSunroofStateMutex);
        switch (mCurrentSunroofState) {
            case SunroofState::SUNROOF_STATE_OPEN:
                mCurrentSunroofState = SunroofState::SUNROOF_STATE_PARTIALLY_OPEN;
                break;
            case SunroofState::SUNROOF_STATE_PARTIALLY_OPEN:
                mCurrentSunroofState = SunroofState::SUNROOF_STATE_CLOSED;
                break;
            default:
                mCurrentSunroofState = SunroofState::SUNROOF_STATE_OPEN;
                break;
        }
        LOG(INFO) << "GetSunroofState: " << SunroofState_Name(mCurrentSunroofState);
        response->set_sunroof_state(mCurrentSunroofState);
        return grpc::Status::OK;
    }

private:
    SunroofState mCurrentSunroofState = SunroofState::SUNROOF_STATE_UNKNOWN;
    std::mutex mCurrentSunroofStateMutex;
};

// Calls the |GetDrivingState| RPC with the provided channel.
// |sdvFqinHeader| is used for a custom header required when connecting to RPC servers.
void callGetDrivingStateRpc(std::shared_ptr<grpc::Channel> channel, std::string sdvFqinHeader) {
    if (channel == nullptr) {
        return;
    }

    auto clusterGrpcStub = Cluster::NewStub(channel);

    const Empty emptyRequest;
    DrivingStateResponse drivingStateResponse;
    grpc::ClientContext context;
    context.AddMetadata("x-sdv-fqin", sdvFqinHeader);
    grpc::Status status =
            clusterGrpcStub->GetDrivingState(&context, emptyRequest, &drivingStateResponse);

    std::ostringstream oss;
    if (status.ok()) {
        LOG(INFO) << "Received DrivingStateResponse: "
                  << com::android::sdv::samples::gateway::cluster::DrivingState_Name(
                             drivingStateResponse.driving_state());
    } else {
        LOG(ERROR) << "Received DrivingStateResponse errorCode: " << status.error_code()
                   << " and errorMessage: " << status.error_message();
    }
}

int main(int, char** argv) {
    // Output logs to stderr in addition to the default logger. This is a convenience
    {
        android::base::InitLogging(argv,
                                   android::base::TeeLogger(android::base::LogdLogger(),
                                                            &android::base::StderrLogger));
    }

    int signalFd = -1;
    sigset_t signalMaskForExit;
    sigemptyset(&signalMaskForExit);
    sigaddset(&signalMaskForExit, SIGINT);
    sigaddset(&signalMaskForExit, SIGTERM);
    sigaddset(&signalMaskForExit, SIGHUP);
    sigaddset(&signalMaskForExit, SIGUSR1);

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

    while (true) {
        LOG(INFO) << "Starting test app";
        gTestApp = std::make_unique<NativeSdvGatewayTestApp>();
        ASDVGateway_InitCommsParams_t initParams{
                .packageName = "com.android.sdv.samples.gateway",
                .serviceBundleName = "NativeTestApp",
                .serviceInstanceName = "default",
        };
        gTestApp->initComms(initParams);

        // After a successful initComms call all operations are thread safe, with the exception of
        // the client deletion. Client deletion can be done in any thread but must not be done while
        // an operation is in progress.

        ASDVGateway_UnitType_t unitType{
                .sdvPackageName = "com.android.sdv.samples.gateway",
                .serviceBundleName = "DtPublisher",
                .unitTypeName = "TirePressure",
        };

        // The fetch function lists all the service unit definitions available for the given unit
        // type
        gTestApp->fetchServiceUnitChanges(unitType);

        // This function sets a callback listener for service unit changes. When the callback for
        // service unit registered is received with the service unit definition, the app subscribes
        // to it using subscribeWithServiceUnitDefinition
        gTestApp->listenForServiceUnitChanges(unitType);

        ASDVGateway_RegisterRpcServerParams_t serverParams{
                .serviceUnitName = "com-android-sdv-samples-gateway-sunroof-sunroof",
                .unitType =
                        ASDVGateway_UnitType_t{
                                .sdvPackageName = "com.android.sdv.samples.gateway",
                                .serviceBundleName = "SunroofServer",
                                .unitTypeName = "sunroof.Sunroof",
                        },
                // createManagedGrpcServer creates the server, clones the params, and fills the
                // actual listeningPort value.
                .listeningPort = 0,
                .serverUnitMetadata =
                        ASDVGateway_ServerUnitMetadata_t{
                                .version = 1,
                        },
        };
        gTestApp->createManagedGrpcServer(serverParams, std::make_shared<SunroofServiceImpl>());

        ASDVGateway_FindRpcServerByNameParams_t rpcParams{
                .packageName = "com.android.sdv.samples.gateway",
                .serviceBundleName = "ClusterServer",
                .serviceUnitName = "com-android-sdv-samples-gateway-cluster-cluster",
        };
        auto grpcChannel = gTestApp->connectToGrpcServer(rpcParams);
        callGetDrivingStateRpc(grpcChannel, gTestApp->getSdvFqinHeader());

        gTestApp->createMirrorPositionAdjustPublicationAndPublishMessagesAsync();

        signalfd_siginfo signalFdInfo;
        bool shouldRestart = false;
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
            } else if (signalFdInfo.ssi_signo == SIGUSR1) {
                LOG(INFO) << "Restart requested.";
                shouldRestart = true;
                break;
            }
        }

        gTestApp->shutdown();
        gTestApp.reset();
        LOG(INFO) << "Graceful shutdown complete";

        if (shouldRestart) {
            sleep(5);
        } else {
            break;
        }
    }

    return 0;
}
