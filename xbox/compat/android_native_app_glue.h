#pragma once
// Xbox: Gegenstück zu android_native_app_glue. UwpApp.cpp legt ein android_app an, ruft android_main() des Spiels auf und
// liefert über ALooper_pollOnce dieselben Befehle (Fenster da/weg, Fokus, Pause) und Eingaben wie Android.
#include <cstdint>
#include "android/native_activity.h"
#include "android/native_window.h"
#include "android/input.h"
#include "android/looper.h"
enum { APP_CMD_INPUT_CHANGED, APP_CMD_INIT_WINDOW, APP_CMD_TERM_WINDOW, APP_CMD_WINDOW_RESIZED, APP_CMD_WINDOW_REDRAW_NEEDED, APP_CMD_CONTENT_RECT_CHANGED,
       APP_CMD_GAINED_FOCUS, APP_CMD_LOST_FOCUS, APP_CMD_CONFIG_CHANGED, APP_CMD_LOW_MEMORY, APP_CMD_START, APP_CMD_RESUME, APP_CMD_SAVE_STATE, APP_CMD_PAUSE,
       APP_CMD_STOP, APP_CMD_DESTROY };
struct android_app;
struct android_poll_source { int32_t id; android_app* app; void (*process)(android_app*, android_poll_source*); };
struct android_app {
    void* userData = nullptr;
    void (*onAppCmd)(android_app*, int32_t) = nullptr;
    int32_t (*onInputEvent)(android_app*, AInputEvent*) = nullptr;
    ANativeActivity* activity = nullptr;
    ANativeWindow* window = nullptr;
    int destroyRequested = 0;
};
void android_main(android_app* app);  // im Spiel (android_main.cpp)
