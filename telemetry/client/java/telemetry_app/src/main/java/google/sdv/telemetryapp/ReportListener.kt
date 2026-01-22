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
import google.sdv.telemetry.ITelemetryReportListener
import google.sdv.telemetry.MetricsReportInfo
import google.sdv.telemetry.MetricsReport


interface ReportListenerCallback {
    fun onReport(reportUuid: String, status: Int, statusMessage: String, report: MetricsReport)
}

class TelemetryReportListener(reportUuid: String, callback: ReportListenerCallback) : ITelemetryReportListener.Stub() {
    val mReportUuid = reportUuid
    val TAG = "google.sdv.telemetry.TelemetryApp.ReportListener"
    val mCallback = callback
    private lateinit var mReport: MetricsReport

    override fun onReport(statusCode: Int, statusMessage: String, report: ByteArray) {

        Log.i(TAG, "Received new report: [$statusCode] [$statusMessage]: $mReportUuid")
        mReport = getReport(report)
        mCallback.onReport(mReportUuid, statusCode, statusMessage, mReport)
    }

    override fun getInterfaceHash(): String {
        return ITelemetryReportListener.HASH
    }

    override fun getInterfaceVersion(): Int {
        return ITelemetryReportListener.VERSION
    }

    fun getReport(reportBytes: ByteArray): MetricsReport {
        return MetricsReport.parseFrom(reportBytes)
    }
}
