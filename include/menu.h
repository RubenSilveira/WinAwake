#ifndef MENU_H
#define MENU_H

#include <stdbool.h>
#include <windows.h>

#include "update.h"

#define IDM_TOGGLE_AWAKE  2001
#define IDM_TOGGLE_START  2002
#define IDM_CHECK_UPDATE  2003
#define IDM_ABOUT         2004
#define IDM_EXIT          2005

void MenuShowContextMenu(HWND hwnd, bool activeStatus, bool activeOnStart, UpdateState updateState);

#endif // MENU_H
