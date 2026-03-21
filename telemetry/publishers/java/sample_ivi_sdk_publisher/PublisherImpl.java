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

import android.util.Log;

import com.android.sdv.telemetry.sdk.configurable_publisher_registry.Publisher;
import com.android.sdv.telemetry.sdk.configurable_publisher_registry.PublisherMetadata;
import com.android.sdv.telemetry.sdk.configurable_publisher_registry.codec.IgnoreCodec;
import com.android.sdv.telemetry.sdk.configurable_publisher_registry.codec.ProtobufCodec;

import com.google.sdv.telemetry.samples.ErrorReportPublisher;

import java.util.Optional;
import java.util.concurrent.Flow;
import java.util.concurrent.SubmissionPublisher;
import java.util.concurrent.atomic.AtomicReference;

public class PublisherImpl extends Publisher<ErrorReportPublisher.ErrorReportData, Void> {
    private static final String TAG = "PublisherImpl";

    private final SubmissionPublisher<ErrorReportPublisher.ErrorReportData> mPublisher =
            new SubmissionPublisher<>();
    private final AtomicReference<Optional<ErrorReportPublisher.ErrorReportData>> mCurrentMessage =
            new AtomicReference<>(Optional.empty());
    private Thread mThread;

    public PublisherImpl(PublisherMetadata metadata) {
        super(
                new ProtobufCodec<>(ErrorReportPublisher.ErrorReportData.parser()),
                new IgnoreCodec(),
                metadata);
    }

    @Override
    public void subscribe(
            Optional<Void> config,
            Flow.Subscriber<ErrorReportPublisher.ErrorReportData> subscriber) {
        Log.i(TAG, "subscribe()");
        mPublisher.subscribe(subscriber);
    }

    @Override
    public Optional<ErrorReportPublisher.ErrorReportData> getOnDemand(Optional<Void> config) {
        Log.i(TAG, "getOnDemand()");
        return mCurrentMessage.get();
    }

    public synchronized void start() {
        if (mThread != null) {
            return;
        }
        mThread =
                new Thread(
                        () -> {
                            try {
                                while (true) {
                                    ErrorReportPublisher.ErrorReportData message =
                                            ErrorReportPublisher.ErrorReportData.newBuilder()
                                                    .setTimestamp(System.currentTimeMillis())
                                                    .build();

                                    Log.i(
                                            TAG,
                                            "Publishing message to "
                                                    + mPublisher.getSubscribers().size()
                                                    + " subscribers");
                                    mCurrentMessage.set(Optional.of(message));
                                    mPublisher.submit(message);

                                    Thread.sleep(10000);
                                }
                            } catch (InterruptedException e) {
                                Thread.currentThread().interrupt();
                            }
                        });
        mThread.setDaemon(true);
        mThread.start();
    }

    public synchronized void stop() {
        if (mThread != null) {
            mThread.interrupt();
            mThread = null;
        }
        mPublisher.close();
    }
}
