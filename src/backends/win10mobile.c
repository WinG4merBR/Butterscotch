#include "platformdefs.h"
#include "log.h"
#include "runner_keyboard.h"
#include "runner_mouse.h"
#include "runner_gamepad.h"

#include "../w10/win10mobile_internal.h"

#define WIN10MOBILE_INPUT_QUEUE_CAPACITY 1024

typedef enum {
    WIN_INPUT_KEY,
    WIN_INPUT_CHARACTER,
    WIN_INPUT_MOUSE_BUTTON,
    WIN_INPUT_GAMEPAD_CONNECTED,
    WIN_INPUT_GAMEPAD_DISCONNECTED,
    WIN_INPUT_GAMEPAD_BUTTON,
    WIN_INPUT_GAMEPAD_BUTTON_VALUE,
    WIN_INPUT_GAMEPAD_AXIS
} WinInputKind;

typedef struct {
    WinInputKind kind;
    int32_t a;
    int32_t b;
    float value;
    char name[64];
} WinInputEvent;

static Runner* gRunner = nullptr;
static char gTitle[512] = {0};
static int32_t gHostWidth = 0;
static int32_t gHostHeight = 0;
static int32_t gRequestedWidth = 0;
static int32_t gRequestedHeight = 0;
static float gCursorNormX = 0.5f;
static float gCursorNormY = 0.5f;
static bool gSwapRequested = false;

static WinInputEvent gInputQueue[WIN10MOBILE_INPUT_QUEUE_CAPACITY];
static int32_t gInputQueueCount = 0;

static void pushInputEvent(const WinInputEvent* event) {
    if (gInputQueueCount >= WIN10MOBILE_INPUT_QUEUE_CAPACITY) {
        logWarn("Win10Mobile: input queue full; dropping event\n");
        return;
    }
    gInputQueue[gInputQueueCount++] = *event;
}

static void pushSimpleEvent(WinInputKind kind, int32_t a, int32_t b, float value, const char* name) {
    WinInputEvent event = {0};
    event.kind = kind;
    event.a = a;
    event.b = b;
    event.value = value;
    if (name != nullptr) {
        snprintf(event.name, sizeof(event.name), "%s", name);
    }
    pushInputEvent(&event);
}

void win10mobileBackendPushKey(int32_t keyCode, bool down) {
    pushSimpleEvent(WIN_INPUT_KEY, keyCode, down ? 1 : 0, 0.0f, nullptr);
}

void win10mobileBackendPushCharacter(uint32_t codePoint) {
    pushSimpleEvent(WIN_INPUT_CHARACTER, (int32_t) codePoint, 0, 0.0f, nullptr);
}

void win10mobileBackendPushMouseButton(int32_t button, bool down) {
    pushSimpleEvent(WIN_INPUT_MOUSE_BUTTON, button, down ? 1 : 0, 0.0f, nullptr);
}

void win10mobileBackendPushGamepadConnected(int32_t device, const char* name) {
    pushSimpleEvent(WIN_INPUT_GAMEPAD_CONNECTED, device, 0, 0.0f, name);
}

void win10mobileBackendPushGamepadDisconnected(int32_t device) {
    pushSimpleEvent(WIN_INPUT_GAMEPAD_DISCONNECTED, device, 0, 0.0f, nullptr);
}

void win10mobileBackendPushGamepadButton(int32_t device, int32_t button, bool down) {
    pushSimpleEvent(WIN_INPUT_GAMEPAD_BUTTON, device, button, down ? 1.0f : 0.0f, nullptr);
}

void win10mobileBackendPushGamepadButtonValue(int32_t device, int32_t button, float value) {
    pushSimpleEvent(WIN_INPUT_GAMEPAD_BUTTON_VALUE, device, button, value, nullptr);
}

void win10mobileBackendPushGamepadAxis(int32_t device, int32_t axis, float value) {
    pushSimpleEvent(WIN_INPUT_GAMEPAD_AXIS, device, axis, value, nullptr);
}

void win10mobileBackendSetWindowSize(int32_t width, int32_t height) {
    if (width > 0) gHostWidth = width;
    if (height > 0) gHostHeight = height;
}

void win10mobileBackendSetCursorNormalized(float x, float y) {
    gCursorNormX = x;
    gCursorNormY = y;
}

const char* win10mobileBackendGetTitle(void) {
    return gTitle;
}

bool win10mobileBackendTakeSwapRequested(void) {
    bool requested = gSwapRequested;
    gSwapRequested = false;
    return requested;
}

void win10mobileBackendResetInput(void) {
    gInputQueueCount = 0;
    gCursorNormX = 0.5f;
    gCursorNormY = 0.5f;
    gSwapRequested = false;
}

static GamepadSlot* getGamepadSlot(int32_t device) {
    if (gRunner == nullptr || gRunner->gamepads == nullptr) return nullptr;
    if (device < 0 || device >= MAX_GAMEPADS) return nullptr;
    return &gRunner->gamepads->slots[device];
}

static void ensureGamepadConnected(GamepadSlot* slot, const char* name) {
    if (gRunner == nullptr || gRunner->gamepads == nullptr || slot == nullptr) return;
    if (!slot->connected) {
        slot->connected = true;
        gRunner->gamepads->connectedCount++;
    }
    if (name != nullptr && name[0] != '\0') {
        snprintf(slot->description, sizeof(slot->description), "%s", name);
    } else if (slot->description[0] == '\0') {
        snprintf(slot->description, sizeof(slot->description), "Gamepad");
    }
}

static void disconnectGamepad(GamepadSlot* slot) {
    if (gRunner == nullptr || gRunner->gamepads == nullptr || slot == nullptr) return;
    if (slot->connected && gRunner->gamepads->connectedCount > 0) {
        gRunner->gamepads->connectedCount--;
    }
    slot->connected = false;
    slot->connectedPrev = false;
    slot->description[0] = '\0';
    slot->guid[0] = '\0';
    memset(slot->buttonDown, 0, sizeof(slot->buttonDown));
    memset(slot->buttonDownPrev, 0, sizeof(slot->buttonDownPrev));
    memset(slot->buttonPressed, 0, sizeof(slot->buttonPressed));
    memset(slot->buttonReleased, 0, sizeof(slot->buttonReleased));
    memset(slot->buttonValue, 0, sizeof(slot->buttonValue));
    memset(slot->axisValue, 0, sizeof(slot->axisValue));
}

static void applyInputEvent(const WinInputEvent* event) {
    if (gRunner == nullptr) return;

    switch (event->kind) {
        case WIN_INPUT_KEY:
            if (event->b) {
                RunnerKeyboard_onKeyDown(gRunner->keyboard, event->a);
            } else {
                RunnerKeyboard_onKeyUp(gRunner->keyboard, event->a);
            }
            break;
        case WIN_INPUT_CHARACTER:
            RunnerKeyboard_onCharacter(gRunner->keyboard, (unsigned int) event->a);
            break;
        case WIN_INPUT_MOUSE_BUTTON:
            if (event->b) {
                RunnerMouse_onButtonDown(gRunner->mouse, event->a);
            } else {
                RunnerMouse_onButtonUp(gRunner->mouse, event->a);
            }
            break;
        case WIN_INPUT_GAMEPAD_CONNECTED: {
            GamepadSlot* slot = getGamepadSlot(event->a);
            if (slot != nullptr) ensureGamepadConnected(slot, event->name);
            break;
        }
        case WIN_INPUT_GAMEPAD_DISCONNECTED: {
            GamepadSlot* slot = getGamepadSlot(event->a);
            if (slot != nullptr) disconnectGamepad(slot);
            break;
        }
        case WIN_INPUT_GAMEPAD_BUTTON: {
            GamepadSlot* slot = getGamepadSlot(event->a);
            if (slot == nullptr || event->b < 0 || event->b >= GP_BUTTON_COUNT) break;
            ensureGamepadConnected(slot, nullptr);
            bool down = event->value != 0.0f;
            bool wasDown = slot->buttonDown[event->b];
            if (down && !wasDown) slot->buttonPressed[event->b] = true;
            if (!down && wasDown) slot->buttonReleased[event->b] = true;
            slot->buttonDown[event->b] = down;
            slot->buttonValue[event->b] = down ? 1.0f : 0.0f;
            break;
        }
        case WIN_INPUT_GAMEPAD_BUTTON_VALUE: {
            GamepadSlot* slot = getGamepadSlot(event->a);
            if (slot == nullptr || event->b < 0 || event->b >= GP_BUTTON_COUNT) break;
            ensureGamepadConnected(slot, nullptr);
            float value = event->value;
            if (value < 0.0f) value = 0.0f;
            if (value > 1.0f) value = 1.0f;
            slot->buttonValue[event->b] = value;
            break;
        }
        case WIN_INPUT_GAMEPAD_AXIS: {
            GamepadSlot* slot = getGamepadSlot(event->a);
            if (slot == nullptr || event->b < 0 || event->b >= GP_AXIS_COUNT) break;
            ensureGamepadConnected(slot, nullptr);
            float value = event->value;
            if (value < -1.0f) value = -1.0f;
            if (value > 1.0f) value = 1.0f;
            slot->axisValue[event->b] = value;
            break;
        }
    }
}

bool platformInit(int32_t reqW, int32_t reqH, const char* title, bool headless, bool fullscreen) {
    (void) title;
    (void) headless;
    (void) fullscreen;

    gRequestedWidth = reqW;
    gRequestedHeight = reqH;
    gTitle[0] = '\0';
    gSwapRequested = false;
    return true;
}

void platformExit(void) {
    gRunner = nullptr;
    gSwapRequested = false;
    gInputQueueCount = 0;
}

void platformInitFunctions(Runner* runner) {
    gRunner = runner;
    runner->setCursor = nullptr;
    runner->currentCursor = GML_CR_DEFAULT;
}

void platformSwapBuffers(void) {
    gSwapRequested = true;
}

void* platformGetProcAddress(MAYBE_UNUSED const char* name) {
    return nullptr;
}

void platformGetMousePos(double* xPos, double* yPos) {
    int32_t width = 0;
    int32_t height = 0;
    platformGetWindowSize(&width, &height);
    if (width <= 0) width = 1;
    if (height <= 0) height = 1;

    if (xPos != nullptr) *xPos = (double) gCursorNormX * width;
    if (yPos != nullptr) *yPos = (double) gCursorNormY * height;
}

bool platformGetWindowSize(int32_t* outW, int32_t* outH) {
    int32_t width = gHostWidth > 0 ? gHostWidth : gRequestedWidth;
    int32_t height = gHostHeight > 0 ? gHostHeight : gRequestedHeight;
    if (width <= 0 || height <= 0) return false;
    if (outW != nullptr) *outW = width;
    if (outH != nullptr) *outH = height;
    return true;
}

bool platformGetScaledWindowSize(int32_t* outW, int32_t* outH) {
    return platformGetWindowSize(outW, outH);
}

void platformSetWindowSize(int32_t width, int32_t height) {
    if (width > 0) gRequestedWidth = width;
    if (height > 0) gRequestedHeight = height;
}

void platformSetWindowTitle(const char* title) {
    if (title == nullptr) title = "";
    snprintf(gTitle, sizeof(gTitle), "%s", title);
    logInfo("Window title: %s\n", gTitle);
}

bool platformHandleEvents(void) {
    int32_t count = gInputQueueCount;
    gInputQueueCount = 0;

    for (int32_t i = 0; i < count; i++) {
        applyInputEvent(&gInputQueue[i]);
    }

    return false;
}

void platformSleepUntil(MAYBE_UNUSED uint64_t time) {
    // The UWP frontend drives frames from CompositionTarget::Rendering.
}
