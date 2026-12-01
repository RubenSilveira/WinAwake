#include "main.h"
#include "update.h"
#include "resource.h"

#include <windows.h>
#include <shellapi.h>
#include <wininet.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define RELEASES_URL      L"https://github.com/RubenSilveira/WinAwake/releases/latest"
#define RELEASES_API_URL  L"https://api.github.com/repos/RubenSilveira/WinAwake/releases/latest"
#define UPDATE_PAGE_LIMIT (8u * 1024u * 1024u)

static UpdateState g_updateState = UPDATE_NOT_CHECKED;

static const char *FindReleaseVersion(const char *page, uint32_t version[4]) {
    const char *match = strstr(page, "\"tag_name\"");
    if (!match) return NULL;

    match = strchr(match, ':');
    if (!match) return NULL;

    match = strchr(match + 1, '"');
    if (!match) return NULL;
    ++match;

    if (*match == 'v' || *match == 'V') ++match;

    const char *cursor = match;
    for (size_t component = 0; component < 4; ++component) {
        if (*cursor < '0' || *cursor > '9') return NULL;
        uint32_t value = 0;
        do {
            uint32_t digit = (uint32_t)(*cursor - '0');
            if (value > (2147483647u - digit) / 10u) return NULL;
            value = value * 10u + digit;
            ++cursor;
        } while (*cursor >= '0' && *cursor <= '9');
        version[component] = value;
        if (component < 3) {
            if (*cursor != '.') return NULL;
            ++cursor;
        }
    }
    return cursor;
}

static bool IsReleaseNewer(const uint32_t releaseVersion[4]) {
    const uint32_t currentVersion[4] = {
        APP_VERSION_MAJOR, APP_VERSION_MINOR, APP_VERSION_BUILD, APP_VERSION_REVISION
    };
    for (size_t i = 0; i < ARRAYSIZE(currentVersion); ++i) {
        if (releaseVersion[i] != currentVersion[i]) {
            return releaseVersion[i] > currentVersion[i];
        }
    }
    return false;
}

static bool CheckForUpdate(void) {
    HINTERNET internet = InternetOpenW(L"WinAwake", INTERNET_OPEN_TYPE_PRECONFIG, NULL, NULL, 0);
    if (!internet) return false;

    char *page = (char *)malloc(UPDATE_PAGE_LIMIT + 1u);
    if (!page) {
        InternetCloseHandle(internet);
        return false;
    }

    bool updateAvailable = false;
    for (unsigned int attempt = 0; attempt < 5; ++attempt) {
        Sleep((attempt * 3u + 1u) * 1000u);
        static const wchar_t headers[] =
            L"User-Agent: WinAwake\r\n"
            L"Accept: application/vnd.github+json\r\n";

        HINTERNET request = InternetOpenUrlW(internet, RELEASES_API_URL,
            headers, (DWORD)-1L,
            INTERNET_FLAG_RELOAD | INTERNET_FLAG_NO_CACHE_WRITE, 0);
        if (!request) continue;

        DWORD statusCode = 0;
        DWORD statusSize = sizeof(statusCode);
        if (!HttpQueryInfoW(request, HTTP_QUERY_STATUS_CODE | HTTP_QUERY_FLAG_NUMBER,
                &statusCode, &statusSize, NULL) || statusCode < 200 || statusCode >= 300) {
            InternetCloseHandle(request);
            continue;
        }

        DWORD total = 0;
        bool readSucceeded = true;
        while (total < UPDATE_PAGE_LIMIT) {
            DWORD bytesRead = 0;
            DWORD available = UPDATE_PAGE_LIMIT - total;
            DWORD chunkSize = available < 4096u ? available : 4096u;
            if (!InternetReadFile(request, page + total, chunkSize, &bytesRead)) {
                readSucceeded = false;
                break;
            }
            if (bytesRead == 0) break;
            total += bytesRead;
        }
        InternetCloseHandle(request);

        if (readSucceeded) {
            page[total] = '\0';
            uint32_t releaseVersion[4];
            if (FindReleaseVersion(page, releaseVersion)) {
                updateAvailable = IsReleaseNewer(releaseVersion);
                break;
            }
        }
    }

    free(page);
    InternetCloseHandle(internet);
    return updateAvailable;
}

static DWORD WINAPI UpdateCheckThread(LPVOID parameter) {
    HWND hwnd = (HWND)parameter;
    BOOL available = CheckForUpdate() ? TRUE : FALSE;
    PostMessageW(hwnd, WM_UPDATE_CHECK_COMPLETE, available, 0);
    return 0;
}

static void StartUpdateCheck(HWND hwnd) {
    g_updateState = UPDATE_CHECKING;
    HANDLE thread = CreateThread(NULL, 0, UpdateCheckThread, hwnd, 0, NULL);
    if (!thread) {
        g_updateState = UPDATE_NOT_CHECKED;
        OutputDebugStringW(L"WinAwake: unable to start update check.\n");
        return;
    }
    CloseHandle(thread);
}

UpdateState UpdateGetState(void) {
    return g_updateState;
}

void UpdateHandleCommand(HWND hwnd) {
    if (g_updateState == UPDATE_AVAILABLE) {
        ShellExecuteW(NULL, L"open", RELEASES_URL, NULL, NULL, SW_SHOWNORMAL);
    } else if (g_updateState == UPDATE_NOT_CHECKED) {
        StartUpdateCheck(hwnd);
    }
}

void UpdateHandleCheckComplete(bool available) {
    g_updateState = available ? UPDATE_AVAILABLE : UPDATE_NOT_AVAILABLE;
}
