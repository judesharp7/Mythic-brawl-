#pragma once

#ifdef __ANDROID__
struct android_app;

namespace mythic {
void runAndroidApp(android_app* app);
}  // namespace mythic
#endif
