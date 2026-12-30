#ifndef _BS_WIN10MOBILE_INTERNAL_H_
#define _BS_WIN10MOBILE_INTERNAL_H_

#include <stdbool.h>
#include <stdint.h>

void win10mobileBackendSetWindowSize(int32_t width, int32_t height);
void win10mobileBackendSetCursorNormalized(float x, float y);
const char* win10mobileBackendGetTitle(void);
bool win10mobileBackendTakeSwapRequested(void);
void win10mobileBackendResetInput(void);

void win10mobileBackendPushKey(int32_t keyCode, bool down);
void win10mobileBackendPushCharacter(uint32_t codePoint);
void win10mobileBackendPushMouseButton(int32_t button, bool down);
void win10mobileBackendPushGamepadConnected(int32_t device, const char* name);
void win10mobileBackendPushGamepadDisconnected(int32_t device);
void win10mobileBackendPushGamepadButton(int32_t device, int32_t button, bool down);
void win10mobileBackendPushGamepadButtonValue(int32_t device, int32_t button, float value);
void win10mobileBackendPushGamepadAxis(int32_t device, int32_t axis, float value);

#endif
