#include "stdio_compat.h"
#include <stdint.h>
#include "string_compat.h"
#include <errno.h>
#include <sys/stat.h>
#ifdef _WIN32
#include <direct.h>
#endif

#include "common.h"
#include "data_win.h"
#include "runner.h"
#include "overlay_file_system.h"
#ifdef USE_MINIAUDIO
#include "ma_audio_system.h"
#endif
#include "noop_audio_system.h"
#include "gl/gl_renderer.h"
#include "stb_ds.h"

#include "log.h"
#include "butterscotch_win10mobile.h"

// ===[ Runner state ]===

static Runner* gRunner = nullptr;

// Global values kept alive across game_change rebuilds
static char* gCurrentDataWinPath = nullptr;
static char* gSavesPath = nullptr;
static YoYoOperatingSystem gReportedOs = OS_UWP;
// The ANGLE window/context owns the default framebuffer (0)
static uint32_t gHostFramebuffer = 0;
static float gWidescreenHackAspectRatio = 0.0f;
static float gFreeCamPanX = 0.0f;
static float gFreeCamPanY = 0.0f;
static float gFreeCamZoom = 1.0f;
static float gNormalizedCursorX = 0.0f;
static float gNormalizedCursorY = 0.0f;
static char gTitle[512] = {0};

// ANGLE does not expose a platformGetWindowSize, so cache the surface size the
// host passes into stepAndDraw and return it through the getWindowSize hook.
static int32_t gWindowW = 0;
static int32_t gWindowH = 0;

static bool win10mobileGetWindowSize(int32_t* outW, int32_t* outH) {
    if (gWindowW <= 0 || gWindowH <= 0) return false;
    if (outW != nullptr) *outW = gWindowW;
    if (outH != nullptr) *outH = gWindowH;
    return true;
}

static void setWindowTitle(const char* title) {
    if (title == nullptr) title = "";
    snprintf(gTitle, sizeof(gTitle), "%s", title);
    logInfo("Window title: %s\n", gTitle);
}

// ===[ Helpers ]===

static void makeSavesDirectory(const char* savesPath) {
#ifdef _WIN32
    int result = _mkdir(savesPath);
#else
    int result = mkdir(savesPath, 0777);
#endif
    if (result != 0 && errno != EEXIST) {
        logWarn("Could not create saves dir %s: %s\n", savesPath, strerror(errno));
    }
}

static char** extractRunnerArguments(char* rawArguments) {
    char* saveptr;
    char* copy = safeStrdup(rawArguments);
    char* token = strtok_r(copy, " \t\r\n", &saveptr);
    char** array = nullptr;

    while (token != nullptr) {
        arrput(array, safeStrdup(token));
        token = strtok_r(nullptr, " \t\r\n", &saveptr);
    }

    free(copy);
    return array;
}

static bool startRunnerFromPath(const char* dataWinPath, const char* savesPath, int32_t osType) {
    requireNotNull(dataWinPath);
    requireNotNull(savesPath);

    if (gRunner != nullptr) {
        logWarn("startRunnerFromPath called while a runner is already alive; ignoring\n");
        return false;
    }

    makeSavesDirectory(savesPath);

    DataWinParserOptions options = {0};
    options.parseGen8 = true;
    options.parseOptn = true;
    options.parseLang = true;
    options.parseExtn = true;
    options.parseSond = true;
    options.parseAgrp = true;
    options.parseSprt = true;
    options.parseBgnd = true;
    options.parsePath = true;
    options.parseScpt = true;
    options.parseGlob = true;
    options.parseShdr = true;
    options.parseFont = true;
    options.parseTmln = true;
    options.parseObjt = true;
    options.parseRoom = true;
    options.parseTgin = true;
    options.parseTpag = true;
    options.parseCode = true;
    options.parseVari = true;
    options.parseFunc = true;
    options.parseStrg = true;
    options.parseTxtr = true;
    options.parseAudo = true;
    options.skipLoadingPreciseMasksForNonPreciseSprites = true;
    options.loadType = DATAWINLOADTYPE_LOAD_IN_MEMORY_AHEAD_OF_TIME;
    options.lazyLoadRooms = false;
    options.eagerlyLoadedRooms = nullptr;

    DataWin* dataWin = DataWin_parse(dataWinPath, options);

    if (dataWin == nullptr) {
        logError("Failed to parse data.win at %s\n", dataWinPath);
        return false;
    }

    char* bundleDir = safeStrdup(dataWinPath);
    bsGetDirname(bundleDir);

    VMContext* vm = VM_create(dataWin);
    Renderer* renderer = GLRenderer_create();
    ((GLModernRenderer*) renderer)->hostFramebuffer = gHostFramebuffer;
    ((GLRenderer*) renderer)->textureFormat = GL_RGBA;
    OverlayFileSystem* overlayFs = OverlayFileSystem_create(bundleDir, savesPath);
    free(bundleDir);

    AudioSystem* audioSystem = nullptr;
#ifdef USE_MINIAUDIO
    audioSystem = (AudioSystem*) MaAudioSystem_create(dataWin);
#endif
    if (audioSystem == nullptr) {
        logWarn("Audio backend unavailable; falling back to silent audio\n");
        audioSystem = (AudioSystem*) NoopAudioSystem_create();
    }

    Runner* runner = Runner_create(dataWin, vm, renderer, (FileSystem*) overlayFs, audioSystem, 0);
    runner->osType = (YoYoOperatingSystem) osType;
    runner->setWindowTitle = setWindowTitle;
    runner->windowHasFocus = nullptr;
    runner->getWindowSize = win10mobileGetWindowSize;

    char* gameArgs[] = { "butterscotch" };
    Runner_setGameArgs(runner, gameArgs, 1);

    const char* initialTitle = dataWin->gen8.displayName;
    if (initialTitle == nullptr || initialTitle[0] == '\0') initialTitle = dataWin->gen8.name;
    setWindowTitle(initialTitle);

    Runner_initFirstRoom(runner);

    char* newDataWinPath = safeStrdup(dataWinPath);
    char* newSavesPath = safeStrdup(savesPath);

    free(gCurrentDataWinPath);
    free(gSavesPath);

    gCurrentDataWinPath = newDataWinPath;
    gSavesPath = newSavesPath;
    gReportedOs = (YoYoOperatingSystem) osType;

    gRunner = runner;
    logInfo("Runner started OK\n");
    return true;
}

static void teardownRunner(void) {
    Runner* runner = gRunner;
    if (runner == nullptr) return;
    gRunner = nullptr;

    runner->audioSystem->vtable->destroy(runner->audioSystem);
    runner->audioSystem = nullptr;
    runner->renderer->vtable->destroy(runner->renderer);

    DataWin* dataWin = runner->dataWin;
    VMContext* vm = runner->vmContext;
    Runner_free(runner);
    VM_free(vm);
    DataWin_free(dataWin);
}

static bool performGameChange(const char* workingDirectory, char* launchParameters) {
    char** newArguments = extractRunnerArguments(launchParameters);

    char* dataWinFilename = nullptr;
    size_t argCount = arrlen(newArguments);
    repeat(argCount, i) {
        if (strcmp(newArguments[i], "-game") == 0 && argCount - 1 > i) {
            dataWinFilename = newArguments[i + 1];
            break;
        }
    }

    if (dataWinFilename == nullptr) {
        logError("Runner: Launch parameters '%s' did not contain a '-game <file>' entry! Shutting down...\n", launchParameters);
        repeat(arrlen(newArguments), i) free(newArguments[i]);
        arrfree(newArguments);
        return false;
    }

    char* parentDir = safeStrdup(gCurrentDataWinPath);
    bsGetDirname(parentDir);

    size_t newPathLen = strlen(parentDir) + strlen(workingDirectory) + 1 + strlen(dataWinFilename) + 1;
    char* newPath = (char*) safeMalloc(newPathLen);
    snprintf(newPath, newPathLen, "%s%s/%s", parentDir, workingDirectory, dataWinFilename);
    free(parentDir);

    char** gameArgs = nullptr;
    arrput(gameArgs, safeStrdup("butterscotch"));
    repeat(arrlen(newArguments), i) {
        arrput(gameArgs, safeStrdup(newArguments[i]));
    }

    teardownRunner();
    bool ok = startRunnerFromPath(newPath, gSavesPath, (int32_t) gReportedOs);

    free(newPath);
    repeat(arrlen(gameArgs), i) free(gameArgs[i]);
    arrfree(gameArgs);
    repeat(arrlen(newArguments), i) free(newArguments[i]);
    arrfree(newArguments);
    return ok;
}

// ===[ Exported API ]===

WIN10MOBILE_API bool win10mobileValidateDataWin(const char* path) {
    if (path == nullptr || path[0] == '\0') return false;

    FILE* file = fopen(path, "rb");
    if (file == nullptr) return false;

    char magic[4];
    size_t readBytes = fread(magic, 1, sizeof(magic), file);
    fclose(file);

    if (readBytes != sizeof(magic)) return false;

    if (memcmp(magic, "FORM", 4) != 0) {
        logWarn("File '%s' is not a GameMaker: Studio WAD (missing FORM header)\n", path);
        return false;
    }
    return true;
}

WIN10MOBILE_API bool win10mobileGetGameDisplayName(const char* dataWinPath, char* outName, int32_t outNameSize) {
    if (dataWinPath == nullptr || dataWinPath[0] == '\0' || outName == nullptr || outNameSize <= 0) return false;
    outName[0] = '\0';

    DataWinParserOptions options = {0};
    options.parseGen8 = true;
    options.parseStrg = true;

    DataWin* dataWin = DataWin_parse(dataWinPath, options);
    if (dataWin == nullptr) return false;

    const char* name = dataWin->gen8.displayName;
    if (name == nullptr || name[0] == '\0') name = dataWin->gen8.name;

    bool ok = false;
    if (name != nullptr && name[0] != '\0') {
        snprintf(outName, (size_t) outNameSize, "%s", name);
        ok = true;
    }

    DataWin_free(dataWin);
    return ok;
}

WIN10MOBILE_API bool win10mobileStartRunner(const char* dataWinPath, const char* savesPath, int32_t osType) {
    if (gRunner != nullptr) {
        logWarn("win10mobileStartRunner called while a runner is already alive; ignoring\n");
        return false;
    }

    int32_t reportedOs = osType;
    if (reportedOs <= 0) reportedOs = WIN10MOBILE_OS_UWP;

    bool ok = startRunnerFromPath(dataWinPath, savesPath, reportedOs);
    gWidescreenHackAspectRatio = 0.0f;
    gFreeCamPanX = 0.0f;
    gFreeCamPanY = 0.0f;
    gFreeCamZoom = 1.0f;
    return ok;
}

WIN10MOBILE_API void win10mobileStopRunner(void) {
    if (gRunner == nullptr) return;

    logInfo("Stopping runner\n");

    teardownRunner();

    free(gCurrentDataWinPath);
    gCurrentDataWinPath = nullptr;
    free(gSavesPath);
    gSavesPath = nullptr;
    gTitle[0] = '\0';
}

WIN10MOBILE_API bool win10mobileIsRunning(void) {
    return gRunner != nullptr;
}

WIN10MOBILE_API const char* win10mobileGetTitle(void) {
    return gTitle;
}

WIN10MOBILE_API void win10mobileBeginFrame(void) {
    Runner* runner = gRunner;
    if (runner == nullptr) return;

    RunnerKeyboard_beginFrame(runner->keyboard);

    RunnerGamepadState* gamepads = runner->gamepads;
    if (gamepads != nullptr) {
        for (int i = 0; i < MAX_GAMEPADS; i++) {
            GamepadSlot* slot = &gamepads->slots[i];
            slot->connectedPrev = slot->connected;
            memset(slot->buttonPressed, 0, sizeof(slot->buttonPressed));
            memset(slot->buttonReleased, 0, sizeof(slot->buttonReleased));
        }
    }

    RunnerMouse_beginFrame(runner->mouse);
}

WIN10MOBILE_API void win10mobileOnKeyDown(int32_t keyCode) {
    Runner* runner = gRunner;
    if (runner == nullptr) return;
    if (keyCode < 0 || keyCode >= GML_KEY_COUNT) return;
    RunnerKeyboard_onKeyDown(runner->keyboard, keyCode);
}

WIN10MOBILE_API void win10mobileOnKeyUp(int32_t keyCode) {
    Runner* runner = gRunner;
    if (runner == nullptr) return;
    if (keyCode < 0 || keyCode >= GML_KEY_COUNT) return;
    RunnerKeyboard_onKeyUp(runner->keyboard, keyCode);
}

WIN10MOBILE_API void win10mobileOnCharacter(int32_t codePoint) {
    Runner* runner = gRunner;
    if (runner == nullptr) return;
    if (codePoint <= 0) return;
    RunnerKeyboard_onCharacter(runner->keyboard, (unsigned int) codePoint);
}

WIN10MOBILE_API void win10mobileSetNormalizedCursorPosition(float x, float y) {
    gNormalizedCursorX = x;
    gNormalizedCursorY = y;
}

WIN10MOBILE_API void win10mobileSetMouseButtonState(int32_t button, bool down) {
    Runner* runner = gRunner;
    if (runner == nullptr) return;

    if (down) {
        RunnerMouse_onButtonDown(runner->mouse, button);
    } else {
        RunnerMouse_onButtonUp(runner->mouse, button);
    }
}

// ===[ Gamepad input ]===

static GamepadSlot* win10mobileGamepadSlot(int32_t device) {
    Runner* runner = gRunner;
    if (runner == nullptr || runner->gamepads == nullptr) return nullptr;
    if (device < 0 || device >= MAX_GAMEPADS) return nullptr;
    return &runner->gamepads->slots[device];
}

static void win10mobileGamepadEnsureConnected(GamepadSlot* slot, const char* name) {
    if (gRunner == nullptr || gRunner->gamepads == nullptr) return;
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

WIN10MOBILE_API void win10mobileGamepadConnected(int32_t device, const char* name) {
    GamepadSlot* slot = win10mobileGamepadSlot(device);
    if (slot == nullptr) return;
    win10mobileGamepadEnsureConnected(slot, name);
}

WIN10MOBILE_API void win10mobileGamepadDisconnected(int32_t device) {
    GamepadSlot* slot = win10mobileGamepadSlot(device);
    if (slot == nullptr) return;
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

WIN10MOBILE_API void win10mobileGamepadButton(int32_t device, int32_t button, bool down) {
    GamepadSlot* slot = win10mobileGamepadSlot(device);
    if (slot == nullptr) return;
    if (button < 0 || button >= GP_BUTTON_COUNT) return;
    win10mobileGamepadEnsureConnected(slot, nullptr);
    bool wasDown = slot->buttonDown[button];
    if (down && !wasDown) slot->buttonPressed[button] = true;
    if (!down && wasDown) slot->buttonReleased[button] = true;
    slot->buttonDown[button] = down;
    slot->buttonValue[button] = down ? 1.0f : 0.0f;
}

WIN10MOBILE_API void win10mobileGamepadButtonValue(int32_t device, int32_t button, float value) {
    GamepadSlot* slot = win10mobileGamepadSlot(device);
    if (slot == nullptr) return;
    if (button < 0 || button >= GP_BUTTON_COUNT) return;
    win10mobileGamepadEnsureConnected(slot, nullptr);
    if (value < 0.0f) value = 0.0f;
    if (value > 1.0f) value = 1.0f;
    slot->buttonValue[button] = value;
}

WIN10MOBILE_API void win10mobileGamepadAxis(int32_t device, int32_t axis, float value) {
    GamepadSlot* slot = win10mobileGamepadSlot(device);
    if (slot == nullptr) return;
    if (axis < 0 || axis >= GP_AXIS_COUNT) return;
    win10mobileGamepadEnsureConnected(slot, nullptr);
    if (value < -1.0f) value = -1.0f;
    if (value > 1.0f) value = 1.0f;
    slot->axisValue[axis] = value;
}

// ===[ Frame step ]===

WIN10MOBILE_API int32_t win10mobileStepAndDraw(int32_t winW, int32_t winH, float deltaTimeSeconds) {
    Runner* runner = gRunner;
    if (runner == nullptr)
        return WIN10MOBILE_STEP_SHOULD_EXIT;

    runner->deltaTime = deltaTimeSeconds * 1000000;

    if (runner->shouldExit)
        return WIN10MOBILE_STEP_SHOULD_EXIT;

    if (runner->pendingWorkingDirectory != nullptr && runner->pendingLaunchParameters != nullptr) {
        char* nextWorkingDirectory = runner->pendingWorkingDirectory;
        char* nextLaunchParameters = runner->pendingLaunchParameters;
        runner->pendingWorkingDirectory = nullptr;
        runner->pendingLaunchParameters = nullptr;

        bool ok = performGameChange(nextWorkingDirectory, nextLaunchParameters);
        free(nextWorkingDirectory);
        free(nextLaunchParameters);
        return ok ? WIN10MOBILE_STEP_CONTINUE : WIN10MOBILE_STEP_SHOULD_EXIT;
    }

    Runner_step(runner);

    runner->freeCamPanX = gFreeCamPanX;
    runner->freeCamPanY = gFreeCamPanY;
    runner->freeCamZoom = (gFreeCamZoom > 0.0f) ? gFreeCamZoom : 1.0f;

    if (deltaTimeSeconds < 0.0f) deltaTimeSeconds = 0.0f;
    if (deltaTimeSeconds > 0.1f) deltaTimeSeconds = 0.1f;
    runner->audioSystem->vtable->update(runner->audioSystem, deltaTimeSeconds);

    if (winW < 1) winW = 1;
    if (winH < 1) winH = 1;
    gWindowW = winW;
    gWindowH = winH;

    Gen8* gen8 = &runner->dataWin->gen8;

    if (!runner->appSurfaceEnabled) {
        runner->applicationWidth = winW;
        runner->applicationHeight = winH;
        runner->usingAppSurface = false;
    } else {
        if (runner->applicationWidth <= 0 || runner->applicationHeight <= 0) {
            runner->applicationWidth = (int32_t) gen8->defaultWindowWidth;
            runner->applicationHeight = (int32_t) gen8->defaultWindowHeight;
        }
        runner->usingAppSurface = true;
    }

    int32_t gameW = runner->applicationWidth;
    int32_t gameH = runner->applicationHeight;

    runner->widescreenExtraWidth = 0;
    runner->widescreenExtraHeight = 0;
    if (gWidescreenHackAspectRatio && runner->usingAppSurface && gameW > 0 && gameH > 0) {
        float nativeAspect = (float) gameW / (float) gameH;
        if (gWidescreenHackAspectRatio > nativeAspect) {
            int32_t targetW = (int32_t) ((float) gameH * gWidescreenHackAspectRatio + 0.5f);
            if (targetW > gameW) {
                runner->widescreenExtraWidth = targetW - gameW;
                gameW = targetW;
            }
        } else if (gWidescreenHackAspectRatio < nativeAspect) {
            int32_t targetH = (int32_t) ((float) gameW / gWidescreenHackAspectRatio + 0.5f);
            if (targetH > gameH) {
                runner->widescreenExtraHeight = targetH - gameH;
                gameH = targetH;
            }
        }
    }

    glBindFramebuffer(GL_FRAMEBUFFER, gHostFramebuffer);
    glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    Runner_drawPre(runner, winW, winH);

    Runner_beginFrame(runner, gameW, gameH, winW, winH, winW, winH);

    Runner_updateMousePosition(runner, winW, winH, gNormalizedCursorX * winW, gNormalizedCursorY * winH);

    Runner_drawViews(runner, gameW, gameH, false);
    runner->renderer->vtable->endFrameInit(runner->renderer);
    Runner_drawPost(runner, winW, winH);
    runner->renderer->vtable->endFrameEnd(runner->renderer);
    Runner_drawGUI(runner, winW, winH, gameW, gameH);

    bool shouldSwap = (runner->pendingRoom == -1);
    Runner_handlePendingRoomChange(runner);

    return shouldSwap ? WIN10MOBILE_STEP_CONTINUE : WIN10MOBILE_STEP_CONTINUE_NO_SWAP;
}

WIN10MOBILE_API void win10mobileSuspendAudio(void) {
    if (gRunner == nullptr || gRunner->audioSystem == nullptr)
        return;

    gRunner->audioSystem->vtable->suspend(gRunner->audioSystem);
}

WIN10MOBILE_API void win10mobileResumeAudio(void) {
    if (gRunner == nullptr || gRunner->audioSystem == nullptr)
        return;

    gRunner->audioSystem->vtable->resume(gRunner->audioSystem);
}

WIN10MOBILE_API int32_t win10mobileGetTargetFrameHz(void) {
    Runner* runner = gRunner;
    if (runner == nullptr || runner->currentRoom == nullptr) return 0;
    return (int32_t) runner->currentRoom->speed;
}

WIN10MOBILE_API int32_t win10mobileGetRoomCount(void) {
    Runner* runner = gRunner;
    if (runner == nullptr || runner->dataWin == nullptr) return 0;
    return (int32_t) runner->dataWin->room.count;
}

WIN10MOBILE_API const char* win10mobileGetRoomName(int32_t roomIndex) {
    Runner* runner = gRunner;
    if (runner == nullptr || runner->dataWin == nullptr) return "";
    if (roomIndex < 0 || (uint32_t) roomIndex >= runner->dataWin->room.count) return "";
    return runner->dataWin->room.rooms[roomIndex].name;
}

WIN10MOBILE_API void win10mobileGotoRoom(int32_t roomIndex) {
    Runner* runner = gRunner;
    if (runner == nullptr || runner->currentRoom == nullptr) return;
    runner->pendingRoom = roomIndex;
}

WIN10MOBILE_API void win10mobileSetWidescreenHackAspectRatio(float aspectRatio) {
    gWidescreenHackAspectRatio = aspectRatio;
}

WIN10MOBILE_API void win10mobileSetFreeCamera(float panX, float panY, float zoom) {
    gFreeCamPanX = panX;
    gFreeCamPanY = panY;
    gFreeCamZoom = zoom;
}
