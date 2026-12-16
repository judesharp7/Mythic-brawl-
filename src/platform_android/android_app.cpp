#include "platform_android/android_app.hpp"

#ifdef __ANDROID__
#include "core/sim.hpp"
#include "platform_android/touch_controls.hpp"
#include "render/gles_renderer.hpp"

#include <EGL/egl.h>
#include <android/input.h>
#include <android/keycodes.h>
#include <android/log.h>
#include <android_native_app_glue.h>
#include <ctime>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "MythicBrawl", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "MythicBrawl", __VA_ARGS__)

namespace mythic {
namespace {

struct EngineContext {
    android_app* app = nullptr;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    int width = 0;
    int height = 0;
    bool animating = false;

    Simulation sim{};
    FixedStepLoop loop{};
    TouchControlMapper controls{};
    GlesRenderer renderer{};
    u16 gamepadButtons = 0;
};

i64 monotonicNowNs() {
    struct timespec ts{};
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return static_cast<i64>(ts.tv_sec) * 1'000'000'000LL + static_cast<i64>(ts.tv_nsec);
}

bool initDisplay(EngineContext* eng) {
    const EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_BLUE_SIZE, 8,
        EGL_GREEN_SIZE, 8,
        EGL_RED_SIZE, 8,
        EGL_ALPHA_SIZE, 8,
        EGL_NONE
    };
    const EGLint ctxAttribs[] = {
        EGL_CONTEXT_CLIENT_VERSION, 3,
        EGL_NONE
    };

    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) {
        LOGE("eglInitialize failed");
        return false;
    }

    EGLConfig config{};
    EGLint numConfigs = 0;
    if (!eglChooseConfig(display, attribs, &config, 1, &numConfigs) || numConfigs == 0) {
        LOGE("eglChooseConfig failed");
        return false;
    }

    EGLSurface surface = eglCreateWindowSurface(display, config, eng->app->window, nullptr);
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttribs);
    if (surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT) {
        LOGE("eglCreateWindowSurface/Context failed");
        return false;
    }

    if (!eglMakeCurrent(display, surface, surface, context)) {
        LOGE("eglMakeCurrent failed");
        return false;
    }

    EGLint w = 0, h = 0;
    eglQuerySurface(display, surface, EGL_WIDTH, &w);
    eglQuerySurface(display, surface, EGL_HEIGHT, &h);

    eng->display = display;
    eng->surface = surface;
    eng->context = context;
    eng->width = w;
    eng->height = h;

    if (!eng->renderer.init()) {
        LOGE("GlesRenderer::init failed");
        return false;
    }
    eng->renderer.resize(w, h);
    eng->animating = true;
    LOGI("MythicBrawl GLES3 display initialized (%dx%d)", w, h);
    return true;
}

void termDisplay(EngineContext* eng) {
    eng->renderer.shutdown();
    if (eng->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(eng->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (eng->context != EGL_NO_CONTEXT) eglDestroyContext(eng->display, eng->context);
        if (eng->surface != EGL_NO_SURFACE) eglDestroySurface(eng->display, eng->surface);
        eglTerminate(eng->display);
    }
    eng->display = EGL_NO_DISPLAY;
    eng->surface = EGL_NO_SURFACE;
    eng->context = EGL_NO_CONTEXT;
    eng->animating = false;
}

void handleCmd(android_app* app, int32_t cmd) {
    auto* eng = static_cast<EngineContext*>(app->userData);
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window != nullptr) {
                initDisplay(eng);
            }
            break;
        case APP_CMD_TERM_WINDOW:
            termDisplay(eng);
            break;
        case APP_CMD_GAINED_FOCUS:
            eng->animating = (eng->display != EGL_NO_DISPLAY);
            break;
        case APP_CMD_LOST_FOCUS:
            eng->animating = false;
            eng->controls.clearAllTouches();
            break;
        default:
            break;
    }
}

int32_t handleInput(android_app* app, AInputEvent* event) {
    auto* eng = static_cast<EngineContext*>(app->userData);
    const int32_t type = AInputEvent_getType(event);

    if (type == AINPUT_EVENT_TYPE_MOTION) {
        const int32_t source = AInputEvent_getSource(event);
        if ((source & AINPUT_SOURCE_JOYSTICK) == AINPUT_SOURCE_JOYSTICK) {
            const float ax = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_X, 0);
            const float ay = AMotionEvent_getAxisValue(event, AMOTION_EVENT_AXIS_Y, 0);
            eng->controls.setGamepadAxis(ax, ay);
            return 1;
        }

        const int32_t action = AMotionEvent_getAction(event);
        const int32_t masked = action & AMOTION_EVENT_ACTION_MASK;
        const int32_t idx = (action & AMOTION_EVENT_ACTION_POINTER_INDEX_MASK) >> AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT;
        const float w = (eng->width > 0) ? static_cast<float>(eng->width) : 1280.0f;
        const float h = (eng->height > 0) ? static_cast<float>(eng->height) : 720.0f;

        if (masked == AMOTION_EVENT_ACTION_DOWN || masked == AMOTION_EVENT_ACTION_POINTER_DOWN) {
            const i32 pid = AMotionEvent_getPointerId(event, idx);
            eng->controls.setTouch(pid, AMotionEvent_getX(event, idx) / w, AMotionEvent_getY(event, idx) / h, true);
        } else if (masked == AMOTION_EVENT_ACTION_UP || masked == AMOTION_EVENT_ACTION_POINTER_UP ||
                   masked == AMOTION_EVENT_ACTION_CANCEL) {
            const i32 pid = AMotionEvent_getPointerId(event, idx);
            eng->controls.setTouch(pid, 0.0f, 0.0f, false);
        } else if (masked == AMOTION_EVENT_ACTION_MOVE) {
            const size_t count = AMotionEvent_getPointerCount(event);
            for (size_t i = 0; i < count; ++i) {
                const i32 pid = AMotionEvent_getPointerId(event, i);
                eng->controls.setTouch(pid, AMotionEvent_getX(event, i) / w, AMotionEvent_getY(event, i) / h, true);
            }
        }
        return 1;
    }

    if (type == AINPUT_EVENT_TYPE_KEY) {
        const int32_t key = AKeyEvent_getKeyCode(event);
        const bool down = (AKeyEvent_getAction(event) == AKEY_EVENT_ACTION_DOWN);
        u16 bit = 0;
        switch (key) {
            case AKEYCODE_DPAD_UP:     bit = BTN_UP; break;
            case AKEYCODE_DPAD_DOWN:   bit = BTN_DOWN; break;
            case AKEYCODE_DPAD_LEFT:   bit = BTN_LEFT; break;
            case AKEYCODE_DPAD_RIGHT:  bit = BTN_RIGHT; break;
            case AKEYCODE_BUTTON_X:
            case AKEYCODE_Z:           bit = BTN_LIGHT; break;
            case AKEYCODE_BUTTON_Y:
            case AKEYCODE_X:           bit = BTN_MEDIUM; break;
            case AKEYCODE_BUTTON_B:
            case AKEYCODE_C:           bit = BTN_HEAVY; break;
            case AKEYCODE_BUTTON_A:
            case AKEYCODE_V:           bit = BTN_SPECIAL; break;
            case AKEYCODE_BUTTON_R1:
            case AKEYCODE_F:           bit = BTN_THROW; break;
            case AKEYCODE_BUTTON_L1:
            case AKEYCODE_G:           bit = BTN_BLOCK; break;
            default: break;
        }
        if (bit != 0) {
            if (down) eng->gamepadButtons |= bit;
            else eng->gamepadButtons &= static_cast<u16>(~bit);
            eng->controls.setGamepadButtons(eng->gamepadButtons);
            return 1;
        }
    }
    return 0;
}

InputFrame computeSparringAiInput(const MatchState& st) {
    InputFrame out{st.frame, 0};
    const auto& p1 = st.players[0];
    const auto& p2 = st.players[1];
    const i32 dist = p1.posX - p2.posX;
    const i32 absDist = (dist >= 0) ? dist : -dist;

    if (absDist > 1100) {
        out.buttons |= (dist < 0) ? BTN_LEFT : BTN_RIGHT;
    } else if ((st.frame % 90U) == 10U) {
        out.buttons |= BTN_LIGHT;
    } else if ((st.frame % 150U) == 40U) {
        out.buttons |= BTN_MEDIUM;
    } else if ((st.frame % 180U) >= 120U && (st.frame % 180U) <= 145U) {
        // Occasionally block
        out.buttons |= (p2.facing > 0) ? BTN_LEFT : BTN_RIGHT;
    }
    return out;
}

}  // namespace

void runAndroidApp(android_app* app) {
    EngineContext eng{};
    eng.app = app;
    eng.sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 20261215U);

    app->userData = &eng;
    app->onAppCmd = handleCmd;
    app->onInputEvent = handleInput;

    i64 lastNs = monotonicNowNs();
    while (true) {
        int events = 0;
        android_poll_source* source = nullptr;
        const int timeoutMs = eng.animating ? 0 : -1;
        while (ALooper_pollOnce(timeoutMs, nullptr, &events, reinterpret_cast<void**>(&source)) >= 0) {
            if (source != nullptr) {
                source->process(app, source);
            }
            if (app->destroyRequested != 0) {
                termDisplay(&eng);
                return;
            }
        }

        const i64 nowNs = monotonicNowNs();
        const i64 deltaNs = nowNs - lastNs;
        lastNs = nowNs;

        if (eng.animating && eng.display != EGL_NO_DISPLAY) {
            if (eng.sim.state().phase == RoundPhase::MatchOver) {
                // Restart demo loop automatically after brief pause
                eng.sim.initMatch(CharacterId::Amadioha, CharacterId::Shango, StageId::SacredOathGround, 20261215U);
            }
            const InputFrame p1In{eng.sim.state().frame, eng.controls.sampleButtons()};
            const InputFrame p2In = computeSparringAiInput(eng.sim.state());
            eng.loop.accumulateAndStep(deltaNs, eng.sim, InputPair{p1In, p2In});

            const RenderSnapshot snap = extractRenderSnapshot(eng.sim);
            eng.renderer.render(snap, eng.controls, /*showHitboxes=*/false);
            eglSwapBuffers(eng.display, eng.surface);
        }
    }
}

}  // namespace mythic
#endif
