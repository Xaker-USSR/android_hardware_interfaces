/*
 * Copyright (C) 2017 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#define LOG_TAG "android.hardware.biometrics.fingerprint@2.1-service"

#include <android/log.h>
#include <binder/ProcessState.h>
#include <hidl/HidlSupport.h>
#include <hidl/HidlTransportSupport.h>
#include <android/hardware/biometrics/fingerprint/2.1/IBiometricsFingerprint.h>
#include <android/hardware/biometrics/fingerprint/2.1/types.h>
#include "BiometricsFingerprint.h"

using android::hardware::biometrics::fingerprint::V2_1::IBiometricsFingerprint;
using android::hardware::biometrics::fingerprint::V2_1::implementation::BiometricsFingerprint;
using android::hardware::configureRpcThreadpool;
using android::hardware::joinRpcThreadpool;
using android::sp;

int main() {
    // The Android 7 Egistec blob talks to the etsd daemon over libbinder
    // (/dev/binder) and etsd delivers enrollment/authentication events back to
    // this process through a BnEtsServiceNative_CB node. Without a libbinder
    // thread pool running in this process those incoming transactions are
    // queued and never dispatched, so the HAL never calls notify(). The A7
    // fingerprintd started its binder pool the same way.
    android::ProcessState::self()->startThreadPool();

    android::sp<IBiometricsFingerprint> bio = BiometricsFingerprint::getInstance();

    // The legacy A7 blob's enroll/authenticate/enumerate calls may block for
    // the whole operation; with only one hwbinder thread a framework cancel()
    // queues behind them and system_server's watchdog kills it. Keep spare
    // threads so cancel() (and other control calls) can always be serviced.
    configureRpcThreadpool(4, true /*callerWillJoin*/);

    if (bio != nullptr) {
        if (::android::OK != bio->registerAsService()) {
            return 1;
        }
    } else {
        ALOGE("Can't create instance of BiometricsFingerprint, nullptr");
    }

    joinRpcThreadpool();

    return 0; // should never get here
}
