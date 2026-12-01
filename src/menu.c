#include "main.h"
#include "menu.h"
#include "resource.h"

#include <windows.h>

static void LoadMenuString(UINT id, wchar_t *buffer, int size) {
    if (!LoadStringW(GetModuleHandleW(NULL), id, buffer, size)) {
        buffer[0] = L'\0';
    }
}

void MenuShowContextMenu(HWND hwnd, bool activeStatus, bool activeOnStart, UpdateState updateState) {
    POINT point;
    GetCursorPos(&point);

    HMENU menu = CreatePopupMenu();
    if (!menu) return;

    wchar_t menuText[128];

    LoadMenuString(IDS_MENU_ACTIVE, menuText, ARRAYSIZE(menuText));
    AppendMenuW(menu, MF_STRING | (activeStatus ? MF_CHECKED : MF_UNCHECKED), IDM_TOGGLE_AWAKE, menuText);

    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);

    LoadMenuString(IDS_MENU_STARTUP, menuText, ARRAYSIZE(menuText));
    AppendMenuW(menu, MF_STRING | (activeOnStart ? MF_CHECKED : MF_UNCHECKED), IDM_TOGGLE_START, menuText);

    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);

    UINT updateFlags = MF_STRING;
    switch (updateState) {
        case UPDATE_CHECKING:
            LoadMenuString(IDS_UPDATE_CHECKING, menuText, ARRAYSIZE(menuText));
            updateFlags |= MF_GRAYED;
            break;
        case UPDATE_AVAILABLE:
            LoadMenuString(IDS_UPDATE_DOWNLOAD, menuText, ARRAYSIZE(menuText));
            break;
        case UPDATE_NOT_AVAILABLE:
            LoadMenuString(IDS_UPDATE_NONE, menuText, ARRAYSIZE(menuText));
            updateFlags |= MF_GRAYED;
            break;
        case UPDATE_NOT_CHECKED:
        default:
            LoadMenuString(IDS_MENU_UPDATE, menuText, ARRAYSIZE(menuText));
            break;
    }
    AppendMenuW(menu, updateFlags, IDM_CHECK_UPDATE, menuText);

    LoadMenuString(IDS_MENU_ABOUT, menuText, ARRAYSIZE(menuText));
    AppendMenuW(menu, MF_STRING, IDM_ABOUT, menuText);

    AppendMenuW(menu, MF_SEPARATOR, 0, NULL);
    
    LoadMenuString(IDS_MENU_EXIT, menuText, ARRAYSIZE(menuText));
    AppendMenuW(menu, MF_STRING, IDM_EXIT, menuText);

    SetForegroundWindow(hwnd);
    TrackPopupMenu(menu, TPM_BOTTOMALIGN | TPM_LEFTALIGN | TPM_RIGHTBUTTON, point.x, point.y, 0, hwnd, NULL);
    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(menu);
}
