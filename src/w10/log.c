#include <stdio.h>

#ifdef _WIN32
#include <windows.h>
#endif

#include "log.h"
#include "butterscotch_win10mobile.h"

// win10mobileLogMessage is declared in butterscotch_win10mobile.h.

#define WIN10MOBILE_LOG_BUFFER_SIZE 2048

static FILE* gLogFile = NULL;

WIN10MOBILE_API void win10mobileSetActiveLogFile(const char* path) {
    if (gLogFile != NULL) {
        fclose(gLogFile);
        gLogFile = NULL;
    }

    if (path == NULL)
        return;

    gLogFile = fopen(path, "w");
    if (gLogFile != NULL)
        setvbuf(gLogFile, NULL, _IONBF, 0);
}

WIN10MOBILE_API void win10mobileLogMessage(const char* message) {
    if (message == NULL) return;
    logInfo("%s\n", message);
}

void platformLog(const logType type, const char *format, va_list va) {
    const char* textPrefix = "";

    switch (type) {
        case LOG_TYPE_NORMAL:
            break;
        case LOG_TYPE_WARNING:
            textPrefix = "Warning: ";
            break;
        case LOG_TYPE_ERROR:
            textPrefix = "Error: ";
            break;
        case LOG_TYPE_DEBUG:
            textPrefix = "Debug: ";
            break;
    }

    char buffer[WIN10MOBILE_LOG_BUFFER_SIZE];
    int written = snprintf(buffer, sizeof(buffer), "%s", textPrefix);
    if (written >= 0 && (size_t) written < sizeof(buffer)) {
        vsnprintf(buffer + written, sizeof(buffer) - (size_t) written, format, va);
    }
    buffer[sizeof(buffer) - 1] = '\0';

#ifdef _WIN32
    OutputDebugStringA(buffer);
#else
    fputs(buffer, stderr);
#endif

    if (gLogFile != NULL) {
        fputs(buffer, gLogFile);
        fflush(gLogFile);
    }
}
