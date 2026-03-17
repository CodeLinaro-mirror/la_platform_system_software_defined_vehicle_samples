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

package google.sdv.telemetry.java.JavaSdkSampleIviPublisher;

import android.app.Service;
import android.content.Intent;
import android.os.IBinder;
import android.os.RemoteException;
import android.util.Log;

import com.android.sdv.telemetry.sdk.configurable_publisher_registry.PublisherMetadata;
import com.android.sdv.telemetry.sdk.configurable_publisher_registry.PublisherName;
import com.android.sdv.telemetry.sdk.configurable_publisher_registry.Registration;
import com.android.sdv.telemetry.sdk.configurable_publisher_registry.Registry;

import com.google.android.sdv.telemetry.schemas.ErrorReportPublisher;

/** JavaSdkSampleIviPublisher */
public class JavaSdkSampleIviPublisher extends Service {
    private static final String TAG = "JavaSdkSampleIviPublisher";
    private static final PublisherName PUBLISHER_NAME =
            new PublisherName("java_sdk_sample_ivi_publisher");

    private static final PublisherMetadata sMetadata =
            new PublisherMetadata(
                    PUBLISHER_NAME,
                    ErrorReportPublisher.getFileDescriptorSet(),
                    ErrorReportPublisher.getMessageFullName(),
                    true // supports on-demand fetching
                    );

    private PublisherImpl mPublisher;
    private Registration mRegistration;

    @Override
    public void onCreate() {
        Log.i(TAG, "onCreate()");
        super.onCreate();

        mPublisher = new PublisherImpl(sMetadata);
        mPublisher.start();

        try {
            Registry registry = new Registry();
            mRegistration = mPublisher.register(registry);
            Log.i(TAG, "Successfully registered publisher: " + PUBLISHER_NAME);
        } catch (RemoteException e) {
            Log.e(TAG, "Failed to register publisher: " + PUBLISHER_NAME, e);
        }
    }

    @Override
    public void onDestroy() {
        Log.i(TAG, "onDestroy()");

        if (mRegistration != null) {
            try {
                mRegistration.close();
                Log.i(TAG, "Successfully unregistered publisher: " + PUBLISHER_NAME);
            } catch (RemoteException e) {
                Log.e(TAG, "Failed to unregister publisher: " + PUBLISHER_NAME, e);
            } finally {
                mRegistration = null;
            }
        }
        if (mPublisher != null) {
            mPublisher.stop();
            mPublisher = null;
        }

        super.onDestroy();
    }

    @Override
    public IBinder onBind(Intent intent) {
        return null;
    }
}
