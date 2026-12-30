#include "stdio_compat.h"
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <errno.h>

#ifdef _WIN32
#include <direct.h>
#endif

#include "miniz.h"

#include "log.h"
#include "butterscotch_win10mobile.h"

#define ZIP_MAX_PATH 1024
#define ZIP_MAX_ROOT 128

static bool zipIsSep(char c) {
    return c == '/' || c == '\\';
}

static bool zipEnsureDir(const char* path) {
    if (path == NULL || path[0] == '\0') return false;
#ifdef _WIN32
    int result = _mkdir(path);
#else
    int result = mkdir(path, 0777);
#endif
    return result == 0 || errno == EEXIST;
}

static void zipNormalizeSlashes(char* path) {
    for (char* p = path; *p; p++) {
        if (*p == '/') *p = '\\';
    }
}

static bool zipSanitizeRelative(const char* filename, const char* root, size_t rootLen, char* out, size_t outSize) {
    if (filename == NULL || filename[0] == '\0') return false;

    const char* p = filename;
    if (rootLen > 0 && strncmp(p, root, rootLen) == 0) {
        p += rootLen;
        if (zipIsSep(*p)) p++;
    }

    while (zipIsSep(*p)) p++;
    if (*p == '\0') return false;

    size_t o = 0;
    bool lastSep = false;
    for (; *p; p++) {
        char c = *p;
        if (zipIsSep(c)) {
            if (o == 0 || lastSep) continue;
            if (o + 1 >= outSize) return false;
            out[o++] = '\\';
            lastSep = true;
        } else {
            if (c == ':') return false;
            if (o + 1 >= outSize) return false;
            out[o++] = c;
            lastSep = false;
        }
    }
    out[o] = '\0';

    if (o == 0 || out[o - 1] == '\\') return false;

    // Reject path traversal components.
    const char* comp = out;
    while (*comp) {
        const char* slash = strchr(comp, '\\');
        size_t len = slash != NULL ? (size_t)(slash - comp) : strlen(comp);
        if (len == 2 && comp[0] == '.' && comp[1] == '.') return false;
        if (slash == NULL) break;
        comp = slash + 1;
    }

    return true;
}

static size_t zipDetectRootPrefix(mz_zip_archive* zip, mz_uint count) {
    char first[ZIP_MAX_ROOT];
    size_t firstLen = 0;
    bool haveFirst = false;
    bool allShare = true;

    for (mz_uint i = 0; i < count; i++) {
        mz_zip_archive_file_stat stat;
        if (!mz_zip_reader_file_stat(zip, i, &stat)) continue;
        if (stat.m_is_directory) continue;

        const char* name = stat.m_filename;
        if (strncmp(name, "__MACOSX/", 9) == 0 || strncmp(name, "__MACOSX\\", 9) == 0) continue;

        const char* sep = NULL;
        for (const char* p = name; *p; p++) {
            if (zipIsSep(*p)) {
                sep = p;
                break;
            }
        }
        if (sep == NULL) {
            allShare = false;
            break;
        }

        size_t len = (size_t)(sep - name);
        if (len == 0 || len >= sizeof(first)) {
            allShare = false;
            break;
        }

        if (!haveFirst) {
            memcpy(first, name, len);
            first[len] = '\0';
            firstLen = len;
            haveFirst = true;
        } else if (len != firstLen || strncmp(name, first, firstLen) != 0) {
            allShare = false;
            break;
        }
    }

    if (haveFirst && allShare) return firstLen;
    return 0;
}

static bool zipEnsureParentDirs(const char* fullPath, size_t baseLen) {
    char dir[ZIP_MAX_PATH];
    size_t len = strlen(fullPath);
    if (len >= sizeof(dir)) return false;
    memcpy(dir, fullPath, len + 1);

    char* lastSlash = strrchr(dir, '\\');
    if (lastSlash == NULL) return true;
    if ((size_t)(lastSlash - dir) <= baseLen) return true;
    *lastSlash = '\0';

    for (size_t i = baseLen + 1; i < strlen(dir); i++) {
        if (dir[i] == '\\') {
            dir[i] = '\0';
            if (!zipEnsureDir(dir)) return false;
            dir[i] = '\\';
        }
    }
    return zipEnsureDir(dir);
}

WIN10MOBILE_API bool win10mobileExtractZip(const char* zipPath, const char* destDir) {
    if (zipPath == NULL || zipPath[0] == '\0' || destDir == NULL || destDir[0] == '\0') return false;

    char destination[ZIP_MAX_PATH];
    if (strlen(destDir) >= sizeof(destination)) {
        logError("Zip: destination path too long\n");
        return false;
    }
    strcpy(destination, destDir);
    zipNormalizeSlashes(destination);
    size_t destLen = strlen(destination);
    while (destLen > 0 && destination[destLen - 1] == '\\') destination[--destLen] = '\0';

    if (!zipEnsureDir(destination)) {
        logError("Zip: failed to create destination folder '%s'\n", destination);
        return false;
    }

    mz_zip_archive zip;
    memset(&zip, 0, sizeof(zip));
    if (!mz_zip_reader_init_file(&zip, zipPath, 0)) {
        logError("Zip: failed to open archive '%s' (error %d)\n", zipPath, (int)mz_zip_get_last_error(&zip));
        return false;
    }

    mz_uint count = mz_zip_reader_get_num_files(&zip);
    size_t rootLen = zipDetectRootPrefix(&zip, count);
    char root[ZIP_MAX_ROOT] = {0};
    if (rootLen > 0) {
        mz_zip_archive_file_stat firstStat;
        for (mz_uint i = 0; i < count; i++) {
            if (mz_zip_reader_file_stat(&zip, i, &firstStat) && !firstStat.m_is_directory) {
                memcpy(root, firstStat.m_filename, rootLen);
                root[rootLen] = '\0';
                break;
            }
        }
    }

    logInfo("Zip: extracting %u entries from %s to %s\n", (unsigned)count, zipPath, destination);

    bool ok = true;
    for (mz_uint i = 0; i < count; i++) {
        mz_zip_archive_file_stat stat;
        if (!mz_zip_reader_file_stat(&zip, i, &stat)) {
            logError("Zip: failed to read entry metadata %u\n", (unsigned)i);
            ok = false;
            break;
        }
        if (stat.m_is_directory) continue;

        const char* name = stat.m_filename;
        if (strncmp(name, "__MACOSX/", 9) == 0 || strncmp(name, "__MACOSX\\", 9) == 0) continue;
        if (stat.m_is_encrypted || !stat.m_is_supported) {
            logError("Zip: unsupported or encrypted entry '%s'\n", name);
            ok = false;
            break;
        }

        char relative[ZIP_MAX_PATH];
        if (!zipSanitizeRelative(name, root, rootLen, relative, sizeof(relative))) {
            logWarn("Zip: skipping unsafe entry '%s'\n", name);
            continue;
        }

        char fullPath[ZIP_MAX_PATH];
        if ((size_t)snprintf(fullPath, sizeof(fullPath), "%s\\%s", destination, relative) >= sizeof(fullPath)) {
            logError("Zip: path too long for entry '%s'\n", name);
            ok = false;
            break;
        }

        if (!zipEnsureParentDirs(fullPath, destLen)) {
            logError("Zip: failed to create parent folder for '%s'\n", relative);
            ok = false;
            break;
        }

        if (!mz_zip_reader_extract_to_file(&zip, i, fullPath, 0)) {
            logError("Zip: failed to extract '%s' (error %d)\n", name, (int)mz_zip_get_last_error(&zip));
            ok = false;
            break;
        }
    }

    mz_zip_reader_end(&zip);
    if (ok) logInfo("Zip: extraction complete\n");
    return ok;
}
