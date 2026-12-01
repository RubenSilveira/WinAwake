#ifndef UPDATE_H
#define UPDATE_H

#include <stdbool.h>
#include <windows.h>

#define WM_UPDATE_CHECK_COMPLETE (WM_APP + 1)

typedef enum UpdateState {
    UPDATE_NOT_CHECKED,
    UPDATE_CHECKING,
    UPDATE_AVAILABLE,
    UPDATE_NOT_AVAILABLE
} UpdateState;

UpdateState UpdateGetState(void);
void UpdateHandleCommand(HWND hwnd);
void UpdateHandleCheckComplete(bool available);

#endif // UPDATE_H
