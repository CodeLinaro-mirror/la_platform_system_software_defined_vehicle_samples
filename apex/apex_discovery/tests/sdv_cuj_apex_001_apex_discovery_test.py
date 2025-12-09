# Copyright 2024 Google LLC

"""
SDV CUJ-APEX-001 Verification Test

Tests APEX Discovery on one SDV VM

"""
from mobly import asserts
from mobly import base_test, test_runner
from mobly.controllers import android_device

class SdvApexDiscoveryVerificationTest(base_test.BaseTestClass):
    def setup_class(self):
        super().setup_class()
        self.device = self.register_controller(android_device)[0]
        self.DISCOVER_APEX_COMMAND = "ls /apex"
        self.APEX_NAME = "com.sdv.google.sample.test1"

    def test_run_sample_apex_discovery(self):
        # Discovers APEX on boot
        self.device.adb.root()
        discover_result = self.device.adb.shell(self.DISCOVER_APEX_COMMAND).decode('utf-8').strip()
        asserts.assert_in(self.APEX_NAME, discover_result)

        # Verifies log on boot
        # TODO: b/357485328 - add logcat verification

        # Discovers APEX after reboot
        self.device.handle_reboot()
        discover_result = self.device.adb.shell(self.DISCOVER_APEX_COMMAND).decode('utf-8').strip()
        asserts.assert_in(self.APEX_NAME, discover_result)

        # Verifies log after reboot
        # TODO: b/357485328 - add logcat verification

if __name__ == '__main__':
    index = sys.argv.index('--')
    sys.argv = sys.argv[:1] + sys.argv[index + 1:]
    test_runner.main()
