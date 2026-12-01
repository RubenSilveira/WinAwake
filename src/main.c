#include "main.h"
#include "about.h"
#include "menu.h"
#include "registry.h"
#include "update.h"
#include "resource.h"

#include <windows.h>
#include <shellapi.h>
#include <sddl.h>
#include <stdio.h>
#include <stdlib.h>
#include <wtsapi32.h>

#define WM_TRAYICON                 (WM_USER + 1)
#define ID_TRAY_ICON                1001
#define TIMER_WORKER                3001

#ifdef _DEBUG
#define WORKER_INTERVAL_MS 5000
#else
#define WORKER_INTERVAL_MS 50000
#endif

static NOTIFYICONDATAW g_nid = {0};
static HICON g_iconAwake = NULL;
static HICON g_iconIdle = NULL;
static bool g_activeStatus = false;
static bool g_isInSession = true;
static bool g_effectivelyActive = false;
static bool g_activeOnStart = false;
static UINT g_wmTaskbarCreated = 0;

static bool IsOnBattery(void) {
    SYSTEM_POWER_STATUS powerStatus;
    return GetSystemPowerStatus(&powerStatus) && powerStatus.ACLineStatus == 0;
}

static bool IsWindows7OrServer2008R2(void) {
    OSVERSIONINFOEXW version = {0};
    ULONGLONG conditionMask = 0;

    version.dwOSVersionInfoSize = sizeof(version);
    version.dwMajorVersion = 6;
    version.dwMinorVersion = 1;
    conditionMask = VerSetConditionMask(conditionMask, VER_MAJORVERSION, VER_EQUAL);
    conditionMask = VerSetConditionMask(conditionMask, VER_MINORVERSION, VER_EQUAL);

    return VerifyVersionInfoW(&version, VER_MAJORVERSION | VER_MINORVERSION, conditionMask);
}

static bool QuerySessionUnlocked(bool *isUnlocked) {
    LPWSTR buffer = NULL;
    DWORD bytesReturned = 0;
    if (!WTSQuerySessionInformationW(WTS_CURRENT_SERVER_HANDLE, WTS_CURRENT_SESSION,
            WTSSessionInfoEx, &buffer, &bytesReturned)) {
        OutputDebugStringW(L"WinAwake: unable to query session state.\n");
        return false;
    }

    if (!buffer) {
        OutputDebugStringW(L"WinAwake: session state query returned no data.\n");
        return false;
    }
    if (bytesReturned < sizeof(WTSINFOEXW)) {
        OutputDebugStringW(L"WinAwake: session state query returned invalid data.\n");
        WTSFreeMemory(buffer);
        return false;
    }

    WTSINFOEXW *sessionInfo = (WTSINFOEXW *)buffer;
    if (sessionInfo->Level != 1) {
        OutputDebugStringW(L"WinAwake: session state query returned an unsupported data level.\n");
        WTSFreeMemory(buffer);
        return false;
    }

    LONG sessionFlags = sessionInfo->Data.WTSInfoExLevel1.SessionFlags;
    WTSFreeMemory(buffer);

    bool legacyWindows = IsWindows7OrServer2008R2();
    if (sessionFlags == WTS_SESSIONSTATE_LOCK) {
        *isUnlocked = legacyWindows;
        return true;
    }
    if (sessionFlags == WTS_SESSIONSTATE_UNLOCK) {
        *isUnlocked = !legacyWindows;
        return true;
    }

    OutputDebugStringW(L"WinAwake: session state query returned an unknown lock state.\n");
    return false;
}

static void LoadResourceString(UINT id, wchar_t *buffer, int size) {
    if (!LoadStringW(GetModuleHandleW(NULL), id, buffer, size)) {
        buffer[0] = L'\0';
    }
}

static void UpdateAwakeState(HWND hwnd, bool active) {
    g_activeStatus = active;
    g_effectivelyActive = active && g_isInSession && !IsOnBattery();

    if (!g_activeStatus) {
        SetThreadExecutionState(ES_CONTINUOUS);
        g_nid.hIcon = g_iconIdle;
        LoadResourceString(IDS_TOOLTIP_IDLE, g_nid.szTip, ARRAYSIZE(g_nid.szTip));
        KillTimer(hwnd, TIMER_WORKER);
    } else if (g_effectivelyActive) {
        SetThreadExecutionState(ES_CONTINUOUS | ES_SYSTEM_REQUIRED | ES_DISPLAY_REQUIRED);
        g_nid.hIcon = g_iconAwake;
        LoadResourceString(IDS_TOOLTIP_ACTIVE, g_nid.szTip, ARRAYSIZE(g_nid.szTip));
        SetTimer(hwnd, TIMER_WORKER, WORKER_INTERVAL_MS, NULL);
    } else {
        SetThreadExecutionState(ES_CONTINUOUS);
        g_nid.hIcon = g_iconIdle;
        LoadResourceString(IDS_TOOLTIP_PAUSED, g_nid.szTip, ARRAYSIZE(g_nid.szTip));
        KillTimer(hwnd, TIMER_WORKER);
    }

    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

static void SendKeepAwakeInput(void) {
    INPUT input;
    ZeroMemory(&input, sizeof(input));
    input.type = INPUT_MOUSE;
    input.mi.dwFlags = MOUSEEVENTF_MOVE;

#ifdef _DEBUG
    DWORD tick = GetTickCount();
    input.mi.dx = (LONG)(15u + tick % 16u) * ((tick & 1u) ? 1 : -1);
    input.mi.dy = (LONG)(15u + (tick >> 8) % 16u) * ((tick & 2u) ? 1 : -1);
#endif

    if (SendInput(1, &input, sizeof(input)) != 1) {
        OutputDebugStringW(L"WinAwake: SendInput failed.\n");
    }
}

static LRESULT CALLBACK WindowProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam) {
    if (message == g_wmTaskbarCreated && g_wmTaskbarCreated != 0) {
        Shell_NotifyIconW(NIM_ADD, &g_nid);
        return 0;
    }

    switch (message) {
        case WM_CREATE: {
            HINSTANCE instance = ((LPCREATESTRUCTW)lParam)->hInstance;
            int cx = GetSystemMetrics(SM_CXSMICON);
            int cy = GetSystemMetrics(SM_CYSMICON);
            g_iconAwake = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_MAIN_ICON), IMAGE_ICON, cx, cy, LR_DEFAULTCOLOR);
            g_iconIdle = (HICON)LoadImageW(instance, MAKEINTRESOURCEW(IDI_IDLE_ICON), IMAGE_ICON, cx, cy, LR_DEFAULTCOLOR);

            g_nid.cbSize = sizeof(NOTIFYICONDATAW);
            g_nid.hWnd = hwnd;
            g_nid.uID = ID_TRAY_ICON;
            g_nid.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
            g_nid.uCallbackMessage = WM_TRAYICON;
            g_nid.hIcon = g_iconIdle;
            LoadResourceString(IDS_APP_NAME, g_nid.szTip, ARRAYSIZE(g_nid.szTip));

            g_activeOnStart = RegistryGetActiveOnStart();
            if (!WTSRegisterSessionNotification(hwnd, NOTIFY_FOR_THIS_SESSION)) {
                OutputDebugStringW(L"WinAwake: unable to register for session notifications.\n");
            }
            if (!QuerySessionUnlocked(&g_isInSession)) {
                g_isInSession = false;
            }
            Shell_NotifyIconW(NIM_ADD, &g_nid);
            UpdateAwakeState(hwnd, g_activeOnStart);
            return 0;
        }

        case WM_TRAYICON:
            if (LOWORD(lParam) == WM_RBUTTONUP || LOWORD(lParam) == WM_CONTEXTMENU) {
                MenuShowContextMenu(hwnd, g_activeStatus, g_activeOnStart, UpdateGetState());
            } else if (LOWORD(lParam) == WM_LBUTTONUP) {
                UpdateAwakeState(hwnd, !g_activeStatus);
            }
            return 0;

        case WM_WTSSESSION_CHANGE:
            switch (wParam) {
                case WTS_SESSION_LOCK:
                case WTS_CONSOLE_DISCONNECT:
                case WTS_REMOTE_DISCONNECT:
                case WTS_SESSION_LOGOFF:
                case WTS_SESSION_TERMINATE:
                    g_isInSession = false;
                    break;
                case WTS_SESSION_UNLOCK:
                    g_isInSession = true;
                    break;
                case WTS_CONSOLE_CONNECT:
                case WTS_REMOTE_CONNECT:
                case WTS_SESSION_LOGON:
                    if (!QuerySessionUnlocked(&g_isInSession)) {
                        g_isInSession = false;
                    }
                    break;
                default:
                    return 0;
            }
            UpdateAwakeState(hwnd, g_activeStatus);
            return 0;

        case WM_POWERBROADCAST:
            if (wParam == PBT_APMSUSPEND) {
                g_isInSession = false;
                UpdateAwakeState(hwnd, g_activeStatus);
                return TRUE;
            }
            if (wParam == PBT_APMRESUMEAUTOMATIC || wParam == PBT_APMRESUMESUSPEND) {
                if (!QuerySessionUnlocked(&g_isInSession)) {
                    g_isInSession = false;
                }
                UpdateAwakeState(hwnd, g_activeStatus);
                return TRUE;
            }
            if (wParam == PBT_APMPOWERSTATUSCHANGE) {
                UpdateAwakeState(hwnd, g_activeStatus);
                return TRUE;
            }
            break;

        case WM_TIMER:
            if (wParam == TIMER_WORKER && g_effectivelyActive) {
                KillTimer(hwnd, TIMER_WORKER);
                SendKeepAwakeInput();
                SetTimer(hwnd, TIMER_WORKER, WORKER_INTERVAL_MS, NULL);
            }
            return 0;

        case WM_UPDATE_CHECK_COMPLETE:
            UpdateHandleCheckComplete(wParam != 0);
            return 0;

        case WM_COMMAND:
            switch (LOWORD(wParam)) {
                case IDM_TOGGLE_AWAKE:
                    UpdateAwakeState(hwnd, !g_activeStatus);
                    break;
                case IDM_TOGGLE_START:
                    g_activeOnStart = !g_activeOnStart;
                    RegistrySetActiveOnStart(g_activeOnStart);
                    break;
                case IDM_CHECK_UPDATE:
                    UpdateHandleCommand(hwnd);
                    break;
                case IDM_ABOUT:
                    AboutOpen();
                    break;
                case IDM_EXIT:
                    DestroyWindow(hwnd);
                    break;
            }
            return 0;

        case WM_DESTROY:
            KillTimer(hwnd, TIMER_WORKER);
            WTSUnRegisterSessionNotification(hwnd);
            SetThreadExecutionState(ES_CONTINUOUS);
            Shell_NotifyIconW(NIM_DELETE, &g_nid);
            if (g_iconAwake) DestroyIcon(g_iconAwake);
            if (g_iconIdle) DestroyIcon(g_iconIdle);
            PostQuitMessage(0);
            return 0;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

static bool BuildMutexName(wchar_t *name, size_t nameSize) {
    HANDLE token;
    if (!OpenProcessToken(GetCurrentProcess(), TOKEN_QUERY, &token)) return false;

    DWORD tokenInfoSize = 0;
    GetTokenInformation(token, TokenUser, NULL, 0, &tokenInfoSize);
    if (GetLastError() != ERROR_INSUFFICIENT_BUFFER || tokenInfoSize == 0) {
        CloseHandle(token);
        return false;
    }

    BYTE *tokenInfo = (BYTE *)malloc(tokenInfoSize);
    if (!tokenInfo) {
        CloseHandle(token);
        return false;
    }

    bool success = false;
    if (GetTokenInformation(token, TokenUser, tokenInfo, tokenInfoSize, &tokenInfoSize)) {
        LPWSTR sidString = NULL;
        TOKEN_USER *user = (TOKEN_USER *)tokenInfo;
        if (ConvertSidToStringSidW(user->User.Sid, &sidString)) {
            int written = swprintf_s(name, nameSize,
                L"Local\\%sFE3D24DB-5C73-4AC0-AB1F-C4E76A45D5C3", sidString);
            success = written >= 0;
            LocalFree(sidString);
        }
    }

    free(tokenInfo);
    CloseHandle(token);
    return success;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow) {
    (void)hPrevInstance;
    (void)lpCmdLine;
    (void)nCmdShow;

    wchar_t mutexName[160];
    if (!BuildMutexName(mutexName, ARRAYSIZE(mutexName))) return 1;

    HANDLE mutex = CreateMutexW(NULL, TRUE, mutexName);
    if (!mutex) return 1;
    if (GetLastError() == ERROR_ALREADY_EXISTS) {
        CloseHandle(mutex);
        return 0;
    }

    g_wmTaskbarCreated = RegisterWindowMessageW(L"TaskbarCreated");
    const wchar_t className[] = L"WinAwakeTrayWindowClass";
    WNDCLASSEXW windowClass = {0};
    windowClass.cbSize = sizeof(WNDCLASSEXW);
    windowClass.lpfnWndProc = WindowProc;
    windowClass.hInstance = hInstance;
    windowClass.lpszClassName = className;

    if (!RegisterClassExW(&windowClass)) {
        CloseHandle(mutex);
        return 1;
    }

    wchar_t appName[128];
    LoadResourceString(IDS_APP_NAME, appName, ARRAYSIZE(appName));
    HWND hwnd = CreateWindowExW(0, className, appName, 0, 0, 0, 0, 0, NULL, NULL, hInstance, NULL);
    if (!hwnd) {
        CloseHandle(mutex);
        return 1;
    }

    MSG message;
    while (GetMessageW(&message, NULL, 0, 0) > 0) {
        TranslateMessage(&message);
        DispatchMessageW(&message);
    }

    CloseHandle(mutex);
    return (int)message.wParam;
}
