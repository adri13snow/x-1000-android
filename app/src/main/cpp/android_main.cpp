#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <android/log.h>
#include <game-activity/native_app_glue/android_native_app_glue.h>
#include <jni.h>
#include <cmath>

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "x1000", __VA_ARGS__)

namespace {

struct State {
    android_app* app = nullptr;
    EGLDisplay display = EGL_NO_DISPLAY;
    EGLSurface surface = EGL_NO_SURFACE;
    EGLContext context = EGL_NO_CONTEXT;
    bool initialized = false;
    bool hasFocus = false;
    float hue = 0.0f;
};

bool initDisplay(State* s) {
    if (s->initialized) return true;
    EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
    if (display == EGL_NO_DISPLAY || !eglInitialize(display, nullptr, nullptr)) return false;

    const EGLint attribs[] = {
        EGL_RENDERABLE_TYPE, EGL_OPENGL_ES3_BIT,
        EGL_SURFACE_TYPE, EGL_WINDOW_BIT,
        EGL_BLUE_SIZE, 8, EGL_GREEN_SIZE, 8, EGL_RED_SIZE, 8,
        EGL_NONE
    };
    EGLConfig config = nullptr;
    EGLint numConfigs = 0;
    if (!eglChooseConfig(display, attribs, &config, 1, &numConfigs) || numConfigs < 1) return false;

    EGLSurface surface = eglCreateWindowSurface(display, config, s->app->window, nullptr);
    const EGLint ctxAttribs[] = {EGL_CONTEXT_CLIENT_VERSION, 3, EGL_NONE};
    EGLContext context = eglCreateContext(display, config, EGL_NO_CONTEXT, ctxAttribs);
    if (surface == EGL_NO_SURFACE || context == EGL_NO_CONTEXT ||
        !eglMakeCurrent(display, surface, surface, context)) {
        return false;
    }

    s->display = display;
    s->surface = surface;
    s->context = context;
    s->initialized = true;
    LOGI("x-1000 Android EGL/GLES3 inicializado");
    return true;
}

void termDisplay(State* s) {
    if (s->display != EGL_NO_DISPLAY) {
        eglMakeCurrent(s->display, EGL_NO_SURFACE, EGL_NO_SURFACE, EGL_NO_CONTEXT);
        if (s->context != EGL_NO_CONTEXT) eglDestroyContext(s->display, s->context);
        if (s->surface != EGL_NO_SURFACE) eglDestroySurface(s->display, s->surface);
        eglTerminate(s->display);
    }
    s->display = EGL_NO_DISPLAY;
    s->surface = EGL_NO_SURFACE;
    s->context = EGL_NO_CONTEXT;
    s->initialized = false;
}

void drawFrame(State* s) {
    if (!s->initialized || s->display == EGL_NO_DISPLAY) return;
    s->hue += 0.005f;
    if (s->hue > 1.0f) s->hue -= 1.0f;
    float r = 0.12f + 0.08f * std::sin(s->hue * 6.2831f);
    float g = 0.14f + 0.08f * std::sin(s->hue * 6.2831f + 2.094f);
    float b = 0.20f + 0.08f * std::sin(s->hue * 6.2831f + 4.188f);
    glClearColor(r, g, b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);
    eglSwapBuffers(s->display, s->surface);
}

void handleCmd(android_app* app, int32_t cmd) {
    auto* s = static_cast<State*>(app->userData);
    switch (cmd) {
        case APP_CMD_INIT_WINDOW:
            if (app->window != nullptr) initDisplay(s);
            break;
        case APP_CMD_TERM_WINDOW:
            termDisplay(s);
            break;
        case APP_CMD_GAINED_FOCUS:
        case APP_CMD_RESUME:
            s->hasFocus = true;
            break;
        case APP_CMD_LOST_FOCUS:
        case APP_CMD_PAUSE:
            s->hasFocus = false;
            break;
        default:
            break;
    }
}

} // namespace

extern "C" {

JNIEXPORT void JNICALL
Java_com_x1000_app_MainActivity_nativeOnMidiDeviceOpened(JNIEnv*, jobject, jobject) {
    LOGI("Dispositivo MIDI conectado");
}

JNIEXPORT void JNICALL
Java_com_x1000_app_MainActivity_nativeOnMidiDeviceClosed(JNIEnv*, jobject) {
    LOGI("Dispositivo MIDI desconectado");
}

void android_main(android_app* app) {
    State state{};
    state.app = app;
    app->userData = &state;
    app->onAppCmd = handleCmd;

    while (true) {
        int events = 0;
        android_poll_source* source = nullptr;
        const int timeoutMs = (state.hasFocus && state.initialized) ? 0 : 16;
        while (ALooper_pollOnce(timeoutMs, nullptr, &events, reinterpret_cast<void**>(&source)) >= 0) {
            if (source) source->process(app, source);
            if (app->destroyRequested != 0) {
                termDisplay(&state);
                return;
            }
        }
        if (app->destroyRequested != 0) {
            termDisplay(&state);
            return;
        }
        if (state.hasFocus && state.initialized) {
            drawFrame(&state);
        }
    }
}

} // extern "C"

