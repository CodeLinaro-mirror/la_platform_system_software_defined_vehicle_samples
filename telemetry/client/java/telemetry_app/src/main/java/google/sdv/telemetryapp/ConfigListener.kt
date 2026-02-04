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

package google.sdv.telemetryapp

import android.util.Log
import google.sdv.telemetry.ITelemetryConfigListListener

class TelemetryConfigListener(
    callId: Int,
    private val configs: MutableList<String>
) : ITelemetryConfigListListener.Stub() {
    val mCallId = callId
    val TAG = "google.sdv.telemetry.TelemetryApp.ITelemetryConfigListListener"


    override fun sendConfigList(statusCode: Int, statusMessage: String, configList: List<String>) {
        Log.i(TAG, "ConfigList Callback: " + statusCode + " Message: " + statusMessage)
        Log.i(TAG, "Configurations available: " + configList.joinToString(separator = ", "))
        configs.addAll(configList)
    }

    override fun getInterfaceHash(): String {
        return ITelemetryConfigListListener.HASH
    }

    override fun getInterfaceVersion(): Int {
        return ITelemetryConfigListListener.VERSION
    }

}
