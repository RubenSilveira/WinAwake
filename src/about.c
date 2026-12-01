#include "main.h"
#include "about.h"

#include <windows.h>
#include <shellapi.h>

#define ABOUT_URL L"https://github.com/RubenSilveira/WinAwake"

void AboutOpen(void) {
    ShellExecuteW(NULL, L"open", ABOUT_URL, NULL, NULL, SW_SHOWNORMAL);
}
