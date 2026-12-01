#include "main.h"
#include "registry.h"

#include <windows.h>
#include <winreg.h>

#define APP_REG_PATH  L"Software\\WinAwake"
#define APP_REG_VALUE L"ActiveOnStart"

bool RegistryGetActiveOnStart(void) {
    HKEY key;
    if (RegOpenKeyExW(HKEY_CURRENT_USER, APP_REG_PATH, 0, KEY_QUERY_VALUE, &key) != ERROR_SUCCESS) {
        return false;
    }

    DWORD value = 0;
    DWORD type = 0;
    DWORD size = sizeof(value);
    LSTATUS status = RegQueryValueExW(key, APP_REG_VALUE, NULL, &type, (BYTE *)&value, &size);
    RegCloseKey(key);
    return status == ERROR_SUCCESS && type == REG_DWORD && value != 0;
}

void RegistrySetActiveOnStart(bool enabled) {
    HKEY key;
    if (RegCreateKeyExW(HKEY_CURRENT_USER, APP_REG_PATH, 0, NULL, 0, KEY_SET_VALUE, NULL, &key, NULL) != ERROR_SUCCESS) {
        OutputDebugStringW(L"WinAwake: unable to open settings registry key.\n");
        return;
    }

    DWORD value = enabled ? 1u : 0u;
    LSTATUS status = RegSetValueExW(key, APP_REG_VALUE, 0, REG_DWORD, (const BYTE *)&value, sizeof(value));
    RegCloseKey(key);
    if (status != ERROR_SUCCESS) {
        OutputDebugStringW(L"WinAwake: unable to save Active on start setting.\n");
    }
}
