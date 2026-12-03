// SPDX-License-Identifier: Apache-2.0

#include <cstdlib>
#include <string>

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android/hardware/sensors/1.0/ISensors.h>
#include <hidl/LegacySupport.h>

using android::hardware::configureRpcThreadpool;
using android::hardware::joinRpcThreadpool;
using android::hardware::sensors::V1_0::ISensors;

namespace {

constexpr char kRetryProperty[] = "vendor.sensors.hal_start_retries";
constexpr int kMaxRetries = 3;

android::status_t registerSensors(
        const android::sp<android::hidl::base::V1_0::IBase>& service,
        const std::string& name) {
    auto sensors = ISensors::castFrom(service).withDefault(nullptr);
    if (sensors == nullptr) {
        return android::BAD_TYPE;
    }

    bool hasSensors = false;
    auto status = sensors->getSensorsList([&](const auto& list) { hasSensors = list.size() != 0; });
    if (!status.isOk()) {
        LOG(ERROR) << "Unable to read the sensor list: " << status.description();
        return android::UNKNOWN_ERROR;
    }

    const int retries = android::base::GetIntProperty(kRetryProperty, 0, 0, kMaxRetries);
    if (!hasSensors) {
        // The Qualcomm HAL discovers sensors during construction. Retry in a new process.
        if (retries < kMaxRetries &&
            android::base::SetProperty(kRetryProperty, std::to_string(retries + 1))) {
            LOG(WARNING) << "No sensors during startup, retry " << retries + 1 << "/"
                         << kMaxRetries;
            return android::NO_INIT;
        }
        LOG(ERROR) << "Registering the sensors HAL with an empty list";
    } else if (retries != 0) {
        android::base::SetProperty(kRetryProperty, "0");
    }

    return sensors->registerAsService(name);
}

}  // namespace

int main() {
    configureRpcThreadpool(2, true);
    if (android::hardware::details::registerPassthroughServiceImplementation(
                ISensors::descriptor, ISensors::descriptor, registerSensors) != android::OK) {
        return EXIT_FAILURE;
    }
    joinRpcThreadpool();
    return EXIT_FAILURE;
}
