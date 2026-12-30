#include <stdbool.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <wchar.h>

#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>

#include "butterscotch_win10mobile.h"

static wchar_t* utf8ToWide(const char* value) {
    if (value == NULL) return NULL;

    int length = MultiByteToWideChar(CP_UTF8, 0, value, -1, NULL, 0);
    if (length <= 0) return NULL;

    wchar_t* result = (wchar_t*) malloc((size_t) length * sizeof(wchar_t));
    if (result == NULL) return NULL;

    if (MultiByteToWideChar(CP_UTF8, 0, value, -1, result, length) <= 0) {
        free(result);
        return NULL;
    }
    return result;
}

static wchar_t* joinPathWide(const wchar_t* directory, const wchar_t* name) {
    if (directory == NULL || name == NULL) return NULL;

    size_t directoryLen = wcslen(directory);
    size_t nameLen = wcslen(name);
    bool needsSeparator = directoryLen > 0 &&
        directory[directoryLen - 1] != L'\\' &&
        directory[directoryLen - 1] != L'/';
    size_t total = directoryLen + (needsSeparator ? 1 : 0) + nameLen + 1;

    wchar_t* result = (wchar_t*) malloc(total * sizeof(wchar_t));
    if (result == NULL) return NULL;

    memcpy(result, directory, directoryLen * sizeof(wchar_t));
    size_t offset = directoryLen;
    if (needsSeparator) result[offset++] = L'\\';
    memcpy(result + offset, name, (nameLen + 1) * sizeof(wchar_t));
    return result;
}

static uint64_t directorySizeWide(const wchar_t* directory) {
    wchar_t* pattern = joinPathWide(directory, L"*");
    if (pattern == NULL) return 0;

    WIN32_FIND_DATAW data;
    HANDLE handle = FindFirstFileW(pattern, &data);
    free(pattern);
    if (handle == INVALID_HANDLE_VALUE) return 0;

    uint64_t total = 0;
    do {
        if (wcscmp(data.cFileName, L".") == 0 || wcscmp(data.cFileName, L"..") == 0)
            continue;
        if ((data.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) != 0)
            continue;

        if ((data.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0) {
            wchar_t* child = joinPathWide(directory, data.cFileName);
            if (child != NULL) {
                total += directorySizeWide(child);
                free(child);
            }
        } else {
            total += ((uint64_t) data.nFileSizeHigh << 32) | (uint64_t) data.nFileSizeLow;
        }
    } while (FindNextFileW(handle, &data));

    FindClose(handle);
    return total;
}

WIN10MOBILE_API uint64_t win10mobileGetDirectorySize(const char* path) {
    if (path == NULL || path[0] == '\0') return 0;

    wchar_t* wide = utf8ToWide(path);
    if (wide == NULL) return 0;

    uint64_t total = directorySizeWide(wide);
    free(wide);
    return total;
}
