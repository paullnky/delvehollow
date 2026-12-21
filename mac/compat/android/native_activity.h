#pragma once
// Mac: Gegenstück zu ANativeActivity mit den Feldern, die das Spiel liest
#include <cstdint>
#include "jni_mac.h"
#include "asset_manager.h"
struct ANativeActivity {
    void* callbacks = nullptr;
    JavaVM* vm = nullptr;               // keine Java-Seite
    JNIEnv* env = nullptr;
    jobject clazz = nullptr;
    const char* internalDataPath = ".";  // ~/Library/Application Support/Delvehollow
    const char* externalDataPath = ".";
    int32_t sdkVersion = 33;             // (unter 35: das Spiel fragt keine Systemleisten ab)
    void* instance = nullptr;
    AAssetManager* assetManager = nullptr;
    const char* obbPath = ".";
};
void ANativeActivity_finish(ANativeActivity* a);  // MacApp.mm: Programm beenden
inline void ANativeActivity_setWindowFlags(ANativeActivity*, uint32_t, uint32_t) {}  // (nur Entwickler-Builds: Bildschirm anlassen)
