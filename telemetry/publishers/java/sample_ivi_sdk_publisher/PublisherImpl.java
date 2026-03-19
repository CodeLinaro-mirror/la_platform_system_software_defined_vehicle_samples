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

import com.google.sdv.telemetry.samples.ErrorReportPublisher;

import google.sdv.telemetry.configurable_publisher_sdk.*;

import java.util.List;
import java.util.Optional;
import java.util.concurrent.CopyOnWriteArrayList;

public class PublisherImpl implements ConfigurablePublisher {
    private static final String SERVICE_NAME = "JavaSdkSampleIviPublisher";

    private byte[] latestMessage;
    private final List<Subscriber> subscribers = new CopyOnWriteArrayList<>();
    private Runnable randomPublisherThread;

    public PublisherImpl() {
        super();
    }

    @Override
    public Optional<byte[]> getLatestMessage(Optional<byte[]> configuration)
            throws ConfigurablePublisherException {
        return Optional.ofNullable(latestMessage);
    }

    @Override
    public ConfigurablePublisherSubscription createSubscription(
            Subscriber subscriber, Optional<byte[]> configuration)
            throws ConfigurablePublisherException {
        this.subscribers.add(subscriber);
        ConfigurablePublisherSubscriptionImpl subInfo =
                new ConfigurablePublisherSubscriptionImpl(subscriber, this.subscribers);
        return subInfo;
    }

    public Thread publishData() {
        randomPublisherThread =
                new Runnable() {
                    @Override
                    public void run() {
                        while (!Thread.interrupted()) {
                            Log.i(
                                    SERVICE_NAME,
                                    "Publishing data to " + subscribers.size() + " subscribers");

                            ErrorReportPublisher.ErrorReportData.Builder err =
                                    ErrorReportPublisher.ErrorReportData.newBuilder();
                            err.setTimestamp(System.currentTimeMillis());
                            latestMessage = err.build().toByteArray();

                            for (Subscriber sub : subscribers) {
                                try {
                                    sub.sendData(latestMessage);
                                } catch (SubscriberException e) {
                                    System.err.println(e);
                                }
                            }

                            try {
                                Thread.sleep(10000);
                            } catch (Exception e) {
                                System.err.println(e);
                            }
                        }
                    }
                };
        Thread thread = new Thread(randomPublisherThread);
        thread.start();
        return thread;
    }
}
