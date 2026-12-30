#ifndef _BS_WIN10MOBILE_H_
#define _BS_WIN10MOBILE_H_

#include <stdint.h>
#include <stdbool.h>

#if defined(_WIN32)
    #if defined(WIN10MOBILE_EXPORTS)
        #define WIN10MOBILE_API __declspec(dllexport)
    #elif defined(WIN10MOBILE_IMPORTS)
        #define WIN10MOBILE_API __declspec(dllimport)
    #else
        #define WIN10MOBILE_API
    #endif
#else
    #define WIN10MOBILE_API
#endif

#ifdef __cplusplus
extern "C" {
#endif

/* Minimum supported Windows 10 Mobile / UWP OS version (Anniversary Update). */
#define WIN10MOBILE_MIN_VERSION "10.0.14393.0"

/* Values match YoYoOperatingSystem in runner.h. */
#define WIN10MOBILE_OS_WINPHONE 7
#define WIN10MOBILE_OS_UWP      18

/* Values match GML_MB_* in runner_mouse.h. */
#define WIN10MOBILE_MOUSE_LEFT   1
#define WIN10MOBILE_MOUSE_RIGHT  2
#define WIN10MOBILE_MOUSE_MIDDLE 3

/* Canonical RunnerGamepad button/axis counts (see runner_gamepad.h). */
#define WIN10MOBILE_GAMEPAD_BUTTON_COUNT 17
#define WIN10MOBILE_GAMEPAD_AXIS_COUNT   4

/* Return values of win10mobileStepAndDraw. */
#define WIN10MOBILE_STEP_CONTINUE         0
#define WIN10MOBILE_STEP_SHOULD_EXIT      1
#define WIN10MOBILE_STEP_CONTINUE_NO_SWAP 2

/* ===[ Lifecycle ]=== */

/* Cheap validation before handing a file to DataWin_parse (which aborts on I/O errors). */
WIN10MOBILE_API bool win10mobileValidateDataWin(const char* path);

/* Reads the GEN8 display name (or internal name) from a WAD without starting the runner. */
WIN10MOBILE_API bool win10mobileGetGameDisplayName(const char* dataWinPath, char* outName, int32_t outNameSize);

/* Extracts a game archive (zip) into destDir; strips a single common top-level folder. */
WIN10MOBILE_API bool win10mobileExtractZip(const char* zipPath, const char* destDir);

/* Recursive size in bytes of a directory tree under LocalState. */
WIN10MOBILE_API uint64_t win10mobileGetDirectorySize(const char* path);

WIN10MOBILE_API bool win10mobileStartRunner(const char* dataWinPath, const char* savesPath, int32_t osType);
WIN10MOBILE_API void win10mobileStopRunner(void);
WIN10MOBILE_API bool win10mobileIsRunning(void);
WIN10MOBILE_API const char* win10mobileGetTitle(void);
WIN10MOBILE_API void win10mobileSetActiveLogFile(const char* path);
WIN10MOBILE_API void win10mobileLogMessage(const char* message);

/* ===[ Frame and input - all render-side calls must run on the UI/EGL thread ]=== */

WIN10MOBILE_API void win10mobileBeginFrame(void);
WIN10MOBILE_API void win10mobileOnKeyDown(int32_t keyCode);
WIN10MOBILE_API void win10mobileOnKeyUp(int32_t keyCode);
WIN10MOBILE_API void win10mobileOnCharacter(int32_t codePoint);
WIN10MOBILE_API void win10mobileSetNormalizedCursorPosition(float x, float y);
WIN10MOBILE_API void win10mobileSetMouseButtonState(int32_t button, bool down);

WIN10MOBILE_API void win10mobileGamepadConnected(int32_t device, const char* name);
WIN10MOBILE_API void win10mobileGamepadDisconnected(int32_t device);
WIN10MOBILE_API void win10mobileGamepadButton(int32_t device, int32_t button, bool down);
WIN10MOBILE_API void win10mobileGamepadButtonValue(int32_t device, int32_t button, float value);
WIN10MOBILE_API void win10mobileGamepadAxis(int32_t device, int32_t axis, float value);

WIN10MOBILE_API int32_t win10mobileStepAndDraw(int32_t winW, int32_t winH, float deltaTimeSeconds);
WIN10MOBILE_API void win10mobileSuspendAudio(void);
WIN10MOBILE_API void win10mobileResumeAudio(void);
WIN10MOBILE_API int32_t win10mobileGetTargetFrameHz(void);

WIN10MOBILE_API int32_t win10mobileGetRoomCount(void);
WIN10MOBILE_API const char* win10mobileGetRoomName(int32_t roomIndex);
WIN10MOBILE_API void win10mobileGotoRoom(int32_t roomIndex);

WIN10MOBILE_API void win10mobileSetWidescreenHackAspectRatio(float aspectRatio);
WIN10MOBILE_API void win10mobileSetFreeCamera(float panX, float panY, float zoom);

#ifdef __cplusplus
}
#endif

#endif /* _BS_WIN10MOBILE_H_ */
