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
import google.sdv.telemetry.ITelemetryReportReadyListener
import google.sdv.telemetry.MetricsReportInfo

interface ReportReadyListenerCallback {
    fun onReportReady(reportInfo: MetricsReportInfo)
}

class TelemetryReadyReportListener(callId: Int, callback: ReportReadyListenerCallback) : ITelemetryReportReadyListener.Stub() {
    val mCallId = callId
    val TAG = "google.sdv.telemetry.TelemetryApp.ReportReadyListener"
    val mCallback = callback

    val reportMap = LinkedHashMap<String, MetricsReportInfo>()

    override fun onReady(reportInfo: MetricsReportInfo) {
        Log.i(TAG, "Received new report info: " + reportInfo.reportUuid + " for config uuid:" + reportInfo.configUuid)
        reportMap.put(reportInfo.configUuid + "_" + reportInfo.reportUuid, reportInfo)
        mCallback.onReportReady(reportInfo)
    }

    override fun getInterfaceHash(): String {
        return ITelemetryReportReadyListener.HASH
    }

    override fun getInterfaceVersion(): Int {
        return ITelemetryReportReadyListener.VERSION
    }
}
