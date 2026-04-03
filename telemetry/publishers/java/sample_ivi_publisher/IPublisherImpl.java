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

package google.sdv.telemetry.java.JavaSampleIviPublisher;

import android.util.Log;

import com.google.sdv.telemetry.samples.ErrorReportPublisher;

import google.sdv.telemetry.configurable_publisher.*;

import java.util.ArrayList;
import java.util.List;

public class IPublisherImpl extends IConfigurablePublisher.Stub {
    private static final String SERVICE_NAME = "JavaSampleIviPublisher";

    private byte[] latestMessage;
    private List<ISubscriber> subscriber = new ArrayList();
    private Runnable randomPublisherThread;

    public IPublisherImpl() {
        super();
    }

    @Override
    public String getInterfaceHash() {
        return "google.sdv.telemetry.java.configurable_publisher";
    }

    @Override
    public int getInterfaceVersion() {
        return 1;
    }

    @Override
    public byte[] getLatestMessage(byte[] config) {
        return latestMessage;
    }

    @Override
    public IConfigurablePublisherSubscription createSubscription(
            ISubscriber subscriber, byte[] configuration) {
        this.subscriber.add(subscriber);
        IPublisherSubscriptionImpl subInfo =
                new IPublisherSubscriptionImpl(subscriber, this.subscriber);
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
                                    "Publishing data to " + subscriber.size() + " subscribers");

                            ErrorReportPublisher.ErrorReportData.Builder err =
                                    ErrorReportPublisher.ErrorReportData.newBuilder();
                            err.setTimestamp(System.currentTimeMillis());
                            latestMessage = err.build().toByteArray();

                            for (ISubscriber sub : subscriber) {
                                try {
                                    sub.sendData(latestMessage);
                                } catch (Exception e) {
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
