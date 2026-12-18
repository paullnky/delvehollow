#pragma once
// Xbox: keine dynamisch nachgeladenen Android-Bibliotheken (Wärmestatus): dlopen liefert immer nullptr
#define RTLD_NOW 2
#define RTLD_LAZY 1
inline void* dlopen(const char*, int) { return nullptr; }
inline void* dlsym(void*, const char*) { return nullptr; }
inline int dlclose(void*) { return 0; }
