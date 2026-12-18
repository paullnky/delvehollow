#pragma once
// Xbox: es gibt keine Java-Seite. Das Spiel prüft vor jedem Java-Aufruf, ob eine JavaVM da ist (activity->vm); auf der Xbox ist sie
// immer nullptr, die Aufrufe unten laufen also nie. Sie sind nur da, damit der Code übersetzt wird.
#include <cstdint>
typedef int32_t jint; typedef int64_t jlong; typedef uint8_t jboolean; typedef float jfloat; typedef double jdouble;
struct _jobject {}; typedef _jobject* jobject; typedef jobject jclass; typedef jobject jstring; typedef jobject jthrowable;
struct _jmethodID {}; typedef _jmethodID* jmethodID; struct _jfieldID {}; typedef _jfieldID* jfieldID;
#define JNI_OK 0
#define JNI_VERSION_1_6 0x00010006
struct JNIEnv {
    jclass FindClass(const char*) { return nullptr; }
    jclass GetObjectClass(jobject) { return nullptr; }
    jmethodID GetMethodID(jclass, const char*, const char*) { return nullptr; }
    jmethodID GetStaticMethodID(jclass, const char*, const char*) { return nullptr; }
    jfieldID GetFieldID(jclass, const char*, const char*) { return nullptr; }
    jint GetIntField(jobject, jfieldID) { return 0; }
    jobject CallObjectMethod(jobject, jmethodID, ...) { return nullptr; }
    jboolean CallBooleanMethod(jobject, jmethodID, ...) { return 0; }
    void CallVoidMethod(jobject, jmethodID, ...) {}
    jint CallStaticIntMethod(jclass, jmethodID, ...) { return 0; }
    jobject NewObject(jclass, jmethodID, ...) { return nullptr; }
    jstring NewStringUTF(const char*) { return nullptr; }
    jobject NewGlobalRef(jobject o) { return o; }
    void DeleteGlobalRef(jobject) {}
    void DeleteLocalRef(jobject) {}
    jboolean ExceptionCheck() { return 0; }
    void ExceptionClear() {}
};
struct JavaVM {
    jint AttachCurrentThread(JNIEnv** e, void*) { *e = nullptr; return -1; }
    jint DetachCurrentThread() { return 0; }
};
