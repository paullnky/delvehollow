#pragma once
// Xbox: das "Fenster" ist das CoreWindow der App; EGL (ANGLE) bekommt es als EGLNativeWindowType
#include <cstdint>
struct ANativeWindow;
inline int32_t ANativeWindow_setBuffersGeometry(ANativeWindow*, int32_t, int32_t, int32_t) { return 0; }
int32_t ANativeWindow_getWidth(ANativeWindow* w);
int32_t ANativeWindow_getHeight(ANativeWindow* w);
