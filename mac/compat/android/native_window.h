#pragma once
// Mac: das "Fenster" ist die Zeichenebene (CALayer) der Ansicht im Programmfenster; EGL (ANGLE) bekommt sie als
// EGLNativeWindowType
#include <cstdint>
struct ANativeWindow;
inline int32_t ANativeWindow_setBuffersGeometry(ANativeWindow*, int32_t, int32_t, int32_t) { return 0; }
int32_t ANativeWindow_getWidth(ANativeWindow* w);
int32_t ANativeWindow_getHeight(ANativeWindow* w);
