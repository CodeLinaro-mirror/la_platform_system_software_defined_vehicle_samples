// Copyright 2025 Google LLC

package com.android.testapp.sdvcarmonitor;

import android.os.RemoteException;
import android.util.Log;
import google.sdv.gateway.client.SdvGatewayClient;
import google.sdv.gateway.client.SdvGatewayRuntimeException;
import google.sdv.gateway.client.ServiceFqin;
import google.sdv.gateway.client.ServiceUnitChangeEventType;
import google.sdv.gateway.client.ServiceUnitChangeListener;
import google.sdv.gateway.client.ServiceUnitDefinition;
import google.sdv.gateway.client.UnitNameDiscoveryArgs;
import io.grpc.ManagedChannel;
import java.io.IOException;
import java.util.concurrent.Executor;

/**
 * Helper for creating gRPC clients once the service unit of the gRPC server is registered. The
 * client stub is cleared if the gRPC server is unregistered.
 */
class GrpcClient<T> {
  /** Factory for gRPC Client stubs */
  static interface StubFactory<T> {
    /**
     * @return a new gRPC Client stub.
     */
    T create(ManagedChannel managedChannel);
  }

  /** Listener for gRPC server events. */
  static interface Listener<T> {
    /**
     * Notifies that the gRPC server is registered and a client stub has been created.
     *
     * @param clientStub the gRPC client stub for interacting with the gRPC server.
     * @param vmName the name of the instance where the gRPC server lives.
     */
    void onServerRegistered(T clientStub, String vmName);

    /** Called when the client stub could not be created although the gRPC server is registered. */
    void onServerRegisteredWithError();

    /** Called after the service unit of a gRPC server has been unregistered. */
    void onServerUnregistered();
  }

  private static String TAG = "GrpcClient";
  private final SdvGatewayClient mGatewayClient;
  private final Object mProcessNetworkLock;
  private final Executor mExecutor;
  private final StubFactory<T> mStubFactory;
  private final Listener<T> mListener;

  private final Object mLock = new Object();
  private ManagedChannel mManagedChannel = null;
  private T mStub = null;
  private AutoCloseable mServiceUnitListenerHandle = null;
  private ServiceUnitDefinition mServiceUnitDefinition = null;

  public GrpcClient(
      SdvGatewayClient gatewayClient,
      Object processNetworkLock,
      Executor executor,
      StubFactory<T> stubFactory,
      Listener<T> listener) {
    if (gatewayClient == null) {
      throw new IllegalArgumentException("gatewayClient is null");
    }
    if (processNetworkLock == null) {
      throw new IllegalArgumentException("processNetworkLock is null");
    }
    if (executor == null) {
      throw new IllegalArgumentException("executor is null");
    }
    if (stubFactory == null) {
      throw new IllegalArgumentException("stubFactory is null");
    }
    mGatewayClient = gatewayClient;
    mProcessNetworkLock = processNetworkLock;
    mExecutor = executor;
    mStubFactory = stubFactory;
    mListener = listener;
  }

  /** Shuts down the channel to a gRPC server and stops listening to service unit updates. */
  public void close() {
    synchronized (mLock) {
      clearStubInternal();
      if (mServiceUnitListenerHandle != null) {
        try {
          mServiceUnitListenerHandle.close();
        } catch (Exception e) {
          Log.e(TAG, "Failed to close listener handle", e);
        }
      }
    }
  }

  /**
   * @return An existing stub for connecting to a gRPC server as a client or null if the server is
   *     not available.
   */
  public T getStub() {
    synchronized (mLock) {
      return mStub;
    }
  }

  /**
   * @return A newly created stub for connecting to a gRPC server as a client or null if the server
   *     is not available.
   */
  public T createChannelAndStub() {
    synchronized (mLock) {
      clearStubInternal();
      return createStubInternal();
    }
  }

  /** Shutdown the channel and stub. */
  public void clearChannelAndStub() {
    synchronized (mLock) {
      clearStubInternal();
    }
  }

  /**
   * Connect to the gRPC server with the specified service unit once it becomes available. The
   * client stub for interacting with the gRPC server is returned by {@link #getStub}.
   *
   * @param sdvPackageName of the gRPC server's service unit.
   * @param serviceBundleName of the gRPC server's service unit.
   * @param serviceUnitName of the gRPC server's service unit.
   */
  public void connectToRpcServerByNameAsync(
      String sdvPackageName, String serviceBundleName, String serviceUnitName) {
    close();
    synchronized (mLock) {
      AutoCloseable handle =
          mGatewayClient.addListenerForServiceUnitChangeByName(
              new UnitNameDiscoveryArgs(
                  "", // sdvVmName
                  sdvPackageName,
                  serviceBundleName,
                  serviceUnitName),
              new ServiceUnitChangeListener() {
                public void onServiceUnitChanged(
                    ServiceUnitChangeEventType eventType,
                    ServiceUnitDefinition serviceUnitDefinition) {
                  mExecutor.execute(
                      () -> {
                        Log.d(
                            TAG,
                            "onServiceUnitChanged eventType: "
                                + eventType
                                + " , sud: "
                                + serviceUnitDefinition);
                        synchronized (mLock) {
                          clearStubInternal();
                          mServiceUnitDefinition = serviceUnitDefinition;
                          if (eventType == ServiceUnitChangeEventType.Registered) {
                            T clientStub = createStubInternal();
                            if (mListener != null) {
                              if (clientStub != null) {
                                final ServiceFqin fqin =
                                    mServiceUnitDefinition.serviceUnitIdentifier.fqin;
                                mListener.onServerRegistered(clientStub, fqin.sdvVmName);
                              } else {
                                mListener.onServerRegisteredWithError();
                              }
                            }
                          } else {
                            if (mListener != null) {
                              mListener.onServerUnregistered();
                            }
                          }
                        }
                      });
                }
              });

      mServiceUnitListenerHandle = handle;
    }
  }

  private void clearStubInternal() {
    if (mManagedChannel != null) {
      mManagedChannel.shutdownNow();
      mManagedChannel = null;
    }
    mStub = null;
  }

  private T createStubInternal() {
    if (mServiceUnitDefinition != null) {
      final ServiceFqin fqin = mServiceUnitDefinition.serviceUnitIdentifier.fqin;
      final String serviceUnitName = mServiceUnitDefinition.serviceUnitIdentifier.serviceUnitName;
      try {
        synchronized (mProcessNetworkLock) {
          mManagedChannel =
              mGatewayClient.connectToRpcServerByName(
                  fqin.sdvVmName, fqin.sdvPackageName, fqin.serviceBundleName, serviceUnitName);
        }
      } catch (IOException e) {
        Log.e(
            TAG,
            "Could not create a communication managed channel for: " + fqin.serviceBundleName,
            e);
      } catch (SdvGatewayRuntimeException e) {
        Log.e(
            TAG,
            fqin.sdvPackageName
                + "."
                + fqin.serviceBundleName
                + "#"
                + serviceUnitName
                + " is not available, error code: "
                + e.getSdvGatewayStatusCode()
                + " and msg: "
                + e.getMessage()
                + ", cannot create channel",
            e);
      } catch (RemoteException e) {
        Log.e(
            TAG,
            "Binder call to create a communication managed channel failed for: "
                + fqin.serviceBundleName,
            e);
      }
    }
    if (mManagedChannel != null) {
      mStub = mStubFactory.create(mManagedChannel);
    }
    return mStub;
  }
}
