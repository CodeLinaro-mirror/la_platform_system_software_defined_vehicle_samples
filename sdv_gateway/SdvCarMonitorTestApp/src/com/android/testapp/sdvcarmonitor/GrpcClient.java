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

package com.android.testapp.sdvcarmonitor;

import android.util.Log;
import google.sdv.gateway.client.ChannelAvailabilityListener;
import google.sdv.gateway.client.RpcChannelDescriptor;
import google.sdv.gateway.client.RpcChannels;
import google.sdv.gateway.client.SdvGatewayClient;
import google.sdv.gateway.client.SdvGatewayRuntimeException;
import google.sdv.gateway.client.SdvGatewayStatusCode;
import google.sdv.gateway.client.ServiceUnitDefinition;
import google.sdv.gateway.client.UnitType;
import io.grpc.ManagedChannel;
import java.util.concurrent.Executor;

/**
 * Helper for creating gRPC clients once the service unit of the gRPC server is registered. The
 * client stub is cleared if the gRPC server is unregistered or the SDV RPC network becomes
 * unavailable.
 */
class GrpcClient<T> implements AutoCloseable {
  private static final String TAG = "GrpcClient";

  /** Factory for gRPC Client stubs */
  interface StubFactory<T> {
    T create(ManagedChannel managedChannel);
  }

  /** Listener for gRPC server availability events. */
  interface Listener<T> {
    /** Called when the gRPC server is registered and the client stub is ready. */
    void onConnected(T stub, String vmName);

    /** Called when the gRPC server is unregistered or the connection is lost. */
    void onDisconnected();
  }

  /** Builder for GrpcClient. */
  public static class Builder<T> {
    private SdvGatewayClient mGatewayClient;
    private Object mProcessNetworkLock;
    private Executor mExecutor;
    private String mServiceFullName;
    private String mChannelName;
    private StubFactory<T> mStubFactory;
    private Listener<T> mListener;

    public Builder<T> setGatewayClient(SdvGatewayClient gatewayClient) {
      mGatewayClient = gatewayClient;
      return this;
    }

    public Builder<T> setProcessNetworkLock(Object processNetworkLock) {
      mProcessNetworkLock = processNetworkLock;
      return this;
    }

    public Builder<T> setExecutor(Executor executor) {
      mExecutor = executor;
      return this;
    }

    public Builder<T> setServiceFullName(String serviceFullName) {
      mServiceFullName = serviceFullName;
      return this;
    }

    public Builder<T> setChannelName(String channelName) {
      mChannelName = channelName;
      return this;
    }

    public Builder<T> setStubFactory(StubFactory<T> stubFactory) {
      mStubFactory = stubFactory;
      return this;
    }

    public Builder<T> setListener(Listener<T> listener) {
      mListener = listener;
      return this;
    }

    public GrpcClient<T> build() {
      GrpcClient<T> client = new GrpcClient<>(mGatewayClient, mProcessNetworkLock, mExecutor,
          mStubFactory, mListener);
      client.connect(new RpcChannelDescriptor.Builder()
          .setServiceFullName(mServiceFullName)
          .setChannelName(mChannelName)
          .build());
      return client;
    }
  }

  private final SdvGatewayClient mGatewayClient;
  private final Object mProcessNetworkLock;
  private final Executor mExecutor;
  private final StubFactory<T> mStubFactory;
  private final Listener<T> mListener;

  private final Object mLock = new Object();
  private boolean mIsClosed = false;
  private ManagedChannel mManagedChannel;
  private T mStub;
  private AutoCloseable mAvailabilityListenerCloseable;
  private RpcChannelDescriptor mDescriptor;

  private GrpcClient(SdvGatewayClient gatewayClient, Object processNetworkLock, Executor executor,
      StubFactory<T> stubFactory, Listener<T> listener) {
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

  /** Starts observing service availability and connects when possible. */
  private void connect(RpcChannelDescriptor descriptor) {
    synchronized (mLock) {
      if (mIsClosed) {
        throw new IllegalStateException("GrpcClient is already closed and cannot be reused.");
      }
      clearInternal();
      if (mAvailabilityListenerCloseable != null) {
        try {
          mAvailabilityListenerCloseable.close();
        } catch (Exception e) {
          Log.e(TAG, "Failed to close handle", e);
        }
        mAvailabilityListenerCloseable = null;
      }
      mDescriptor = descriptor;
      try {
        mAvailabilityListenerCloseable = RpcChannels.addChannelAvailabilityListener(
            mGatewayClient,
            mDescriptor,
            new GrpcChannelAvailabilityListener());
      } catch (SdvGatewayRuntimeException e) {
        Log.e(TAG, "Failed to add availability listener", e);
      }
    }
  }

  /** Closes the client, stops observing service availability, and disconnects.
   * The object is no longer usable after this. */
  @Override
  public void close() {
    synchronized (mLock) {
      mIsClosed = true;
      clearInternal();
      if (mAvailabilityListenerCloseable != null) {
        try {
          mAvailabilityListenerCloseable.close();
        } catch (Exception e) {
          Log.e(TAG, "Failed to close handle", e);
        }
        mAvailabilityListenerCloseable = null;
      }
    }
  }

  /** Refreshes the connection based on current service and network availability. */
  public void refresh() {
    synchronized (mLock) {
      if (mIsClosed) return;
      boolean wasConnected = (mStub != null);
      clearInternal();
      if (mDescriptor == null) return;

      if (mGatewayClient.isProcessBoundToSdvRpcNetworkInterface()) {
        tryConnect(wasConnected);
      } else if (wasConnected && mListener != null) {
        mListener.onDisconnected();
      }
    }
  }

  /** Returns the existing stub or null if not connected. */
  public T getStub() {
    synchronized (mLock) {
      return mStub;
    }
  }

  private void clearInternal() {
    if (mManagedChannel != null) {
      mManagedChannel.shutdownNow();
      mManagedChannel = null;
    }
    mStub = null;
  }

  private class GrpcChannelAvailabilityListener implements ChannelAvailabilityListener {
    @Override
    public void onChannelAvailabilityChanged(String channelName, int event) {
      mExecutor.execute(() -> {
        Log.d(TAG, "onChannelAvailabilityChanged: " + channelName + ", event: " + event);
        if (event == ChannelAvailabilityListener.UNAVAILABLE) {
          synchronized (mLock) {
            boolean wasConnected = (mStub != null);
            clearInternal();
            if (wasConnected && mListener != null) {
              mListener.onDisconnected();
            }
          }
        } else {
          refresh();
        }
      });
    }
  }

  private void tryConnect(boolean wasConnected) {
    try {
      synchronized (mProcessNetworkLock) {
        mManagedChannel = RpcChannels.createChannel(mGatewayClient, mDescriptor);
      }
      mStub = mStubFactory.create(mManagedChannel);
      notifyConnected();
    } catch (SdvGatewayRuntimeException e) {
      Log.w(
          TAG,
          "Failed to connect to " + mDescriptor.getServiceFullName() + ": " + e.getMessage());
      if (wasConnected && mListener != null) {
        mListener.onDisconnected();
      }
    }
  }

  private void notifyConnected() {
    if (mListener == null) {
      return;
    }
    String vmName = getVmName(mDescriptor);
    if (vmName.isEmpty()) {
      throw new SdvGatewayRuntimeException(
          SdvGatewayStatusCode.NOT_FOUND,
          "Could not find VM name for " + mDescriptor.getChannelName());
    }
    mListener.onConnected(mStub, vmName);
  }

  private String getVmName(RpcChannelDescriptor descriptor) {
    try {
      UnitType unitType = UnitType.fromFullyQualifiedName(descriptor.getServiceFullName());
      ServiceUnitDefinition[] units = mGatewayClient.listServiceUnitsByType(unitType);
      if (units != null) {
        for (ServiceUnitDefinition unit : units) {
          if (unit.serviceUnitIdentifier.serviceUnitName.equals(descriptor.getChannelName())) {
            return unit.serviceUnitIdentifier.fqin.sdvVmName;
          }
        }
      }
    } catch (SdvGatewayRuntimeException e) {
      Log.e(TAG, "Failed to get VM name", e);
    }
    return "";
  }
}
