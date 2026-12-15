#include "platform_android/android_app.hpp"
#include <android/log.h>
#include <android_native_app_glue.h>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MythicBrawl", __VA_ARGS__)

extern "C" void android_main(struct android_app* state) {
    LOGI("MythicBrawl android_main starting");
    mythic::runAndroidApp(state);
}
