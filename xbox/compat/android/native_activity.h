#pragma once
// Xbox: Gegenstück zu ANativeActivity mit den Feldern, die das Spiel liest
#include <cstdint>
#include "jni_uwp.h"
#include "asset_manager.h"
struct ANativeActivity {
    void* callbacks = nullptr;
    JavaVM* vm = nullptr;               // keine Java-Seite
    JNIEnv* env = nullptr;
    jobject clazz = nullptr;
    const char* internalDataPath = ".";  // LocalState der App
    const char* externalDataPath = ".";
    int32_t sdkVersion = 33;
    void* instance = nullptr;
    AAssetManager* assetManager = nullptr;
    const char* obbPath = ".";
};
void ANativeActivity_finish(ANativeActivity* a);  // UwpApp.cpp: App beenden
