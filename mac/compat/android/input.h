#pragma once
// Mac: Eingabe-Ereignisse wie auf Android. MacApp.mm erzeugt sie aus der Maus (ein Finger auf dem Bildschirm), der Tastatur
// und einem Controller (Tasten und Achsen, Quelle Gamepad/Joystick).
#include <cstddef>
#include <cstdint>
#include "keycodes.h"
struct AInputEvent;
enum { AINPUT_EVENT_TYPE_KEY = 1, AINPUT_EVENT_TYPE_MOTION = 2 };
enum { AINPUT_SOURCE_KEYBOARD = 0x00000101, AINPUT_SOURCE_DPAD = 0x00000201, AINPUT_SOURCE_GAMEPAD = 0x00000401, AINPUT_SOURCE_TOUCHSCREEN = 0x00001002,
       AINPUT_SOURCE_JOYSTICK = 0x01000010 };
enum { AKEY_EVENT_ACTION_DOWN = 0, AKEY_EVENT_ACTION_UP = 1 };
enum { AMETA_NONE = 0, AMETA_SHIFT_ON = 0x01, AMETA_ALT_ON = 0x02, AMETA_CTRL_ON = 0x1000, AMETA_META_ON = 0x10000 };
enum { AMOTION_EVENT_ACTION_MASK = 0xff, AMOTION_EVENT_ACTION_POINTER_INDEX_MASK = 0xff00, AMOTION_EVENT_ACTION_POINTER_INDEX_SHIFT = 8,
       AMOTION_EVENT_ACTION_DOWN = 0, AMOTION_EVENT_ACTION_UP = 1, AMOTION_EVENT_ACTION_MOVE = 2, AMOTION_EVENT_ACTION_CANCEL = 3,
       AMOTION_EVENT_ACTION_POINTER_DOWN = 5, AMOTION_EVENT_ACTION_POINTER_UP = 6 };
enum { AMOTION_EVENT_AXIS_X = 0, AMOTION_EVENT_AXIS_Y = 1, AMOTION_EVENT_AXIS_Z = 11, AMOTION_EVENT_AXIS_RX = 12, AMOTION_EVENT_AXIS_RY = 13, AMOTION_EVENT_AXIS_RZ = 14,
       AMOTION_EVENT_AXIS_HAT_X = 15, AMOTION_EVENT_AXIS_HAT_Y = 16, AMOTION_EVENT_AXIS_LTRIGGER = 17, AMOTION_EVENT_AXIS_RTRIGGER = 18,
       AMOTION_EVENT_AXIS_GAS = 22, AMOTION_EVENT_AXIS_BRAKE = 23 };
int32_t AInputEvent_getType(const AInputEvent* e);
int32_t AInputEvent_getSource(const AInputEvent* e);
int32_t AKeyEvent_getAction(const AInputEvent* e);
int32_t AKeyEvent_getKeyCode(const AInputEvent* e);
int32_t AKeyEvent_getMetaState(const AInputEvent* e);
int32_t AKeyEvent_getRepeatCount(const AInputEvent* e);
int32_t AMotionEvent_getAction(const AInputEvent* e);
size_t AMotionEvent_getPointerCount(const AInputEvent* e);
int32_t AMotionEvent_getPointerId(const AInputEvent* e, size_t i);
float AMotionEvent_getX(const AInputEvent* e, size_t i);
float AMotionEvent_getY(const AInputEvent* e, size_t i);
float AMotionEvent_getAxisValue(const AInputEvent* e, int32_t axis, size_t i);
