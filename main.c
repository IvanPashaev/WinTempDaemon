#define WIN32_LEAN_AND_MEAN

#include <windows.h>
#include <windowsx.h>
#include <commctrl.h>
#include <tchar.h>
#include <shellapi.h>
#include <stdbool.h>
#include "main.h"
#include "work_with_videocards.h"

#include "resource.h"

// These defines are for the popup menu
#define IDM_RESTORE 1000
#define IDM_EXIT 1001
#define IDI_TRAY 1002
// To exchange message between tray and dialog
#define WM_SHELLNOTIFY  WM_USER+5 

/** Global variables ********************************************************/

//Handle to application
static HANDLE ghInstance;
//handle to Tray Icon PopUp menu;
static HANDLE hPopupMenu;

static int g_state = -1;

NOTIFYICONDATA icon_data = { sizeof(icon_data)};

int SetTrayIcon(HWND hWnd, int iconId, LPCWSTR tip) {

    //load icon to hIcon
    HICON hIcon = (HICON)LoadImageW(
        ghInstance,
        MAKEINTRESOURCEW(iconId),
        IMAGE_ICON,
        GetSystemMetrics(SM_CXSMICON),
        GetSystemMetrics(SM_CXSMICON),
        LR_DEFAULTCOLOR
    );

    if (!hIcon) return false;

    //just write standard information into nid
    NOTIFYICONDATA nid = { 0 };
    nid.cbSize = sizeof(nid);
    nid.hWnd = hWnd;
    nid.uID = 1;
    nid.uFlags = NIF_ICON | NIF_TIP;
    nid.hIcon = hIcon;
    //safe copy text into tip
    if (tip) lstrcpynW(nid.szTip, tip, ARRAYSIZE(nid.szTip));

    BOOL ok = Shell_NotifyIconW(NIM_MODIFY, &nid);

    DestroyIcon(hIcon);
    return ok;
}

void UpdateTrayByTemp(HWND hwnd, int temp) {
    int state;
    int iconId;
    LPCWSTR tip = L"Normal";

    
    if (temp < 35) {
        state = 2; iconId = IDI_ICON2; tip = L"Low";
    }
    else if (temp < 75) {
        state = 3; iconId = IDI_ICON3; tip = L"Normal";
    }
    else if (temp < 90) {
        state = 4; iconId = IDI_ICON4; tip = L"High";
    }
    else if (temp < 100) {
        state = 5; iconId = IDI_ICON5; tip = L"Critical";
    }

    if (state == g_state) return;

    g_state = state;
    SetTrayIcon(hwnd,iconId,tip);
}

LRESULT CALLBACK TrayWndProc(HWND hwnd,UINT msg,WPARAM wparam,LPARAM lparam) {
    if (msg == (WM_APP + 1) && LOWORD(lparam) == WM_RBUTTONUP) {
        POINT pt;
        GetCursorPos(&pt);

        HMENU hmenu = CreatePopupMenu();
        wchar_t buf[32];
        unsigned int temp = 0;
        try_universal_temp(&temp);
        swprintf_s(buf, 32, L"%u\u00B0C", temp);
        AppendMenuW(hmenu, MF_STRING | MF_GRAYED, IDI_TRAY, buf);
        AppendMenuW(hmenu, MF_SEPARATOR, 0, NULL);
        AppendMenuW(hmenu, MF_STRING, IDM_EXIT, L"Exit");

        SetForegroundWindow(hwnd);
        TrackPopupMenu(hmenu,TPM_RIGHTBUTTON, pt.x,pt.y,0,hwnd, NULL);
        DestroyMenu(hmenu);
        return 0;
    }

    if (msg == WM_COMMAND && LOWORD(wparam) == IDM_EXIT) {
        DestroyWindow(hwnd);
        return 0;
    }

    if (msg == WM_DESTROY) {
        PostQuitMessage(0);
        return 0;
    }

    if (msg == WM_CREATE) {
        SetTimer(hwnd,1,1000,NULL);
        return 0;
    }

    if (msg == WM_TIMER) {
        if (wparam == 1) {
            unsigned int temp = 0;
            try_universal_temp(&temp);
            UpdateTrayByTemp(hwnd,temp);
            return 0;
        }
    }

    return DefWindowProcW(hwnd,msg,wparam,lparam);
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpszCmdLine, int nCmdShow)
{
    WNDCLASSEXW wcx;

    ghInstance = hInstance;
    bool running = true;

    // Get system dialog information.
    wcx.cbSize = sizeof(wcx);
    if (!GetClassInfoEx(NULL, MAKEINTRESOURCE(32770), &wcx))
        return 0;

    // Add our own stuff.
    wcx.lpfnWndProc = TrayWndProc;
    wcx.hInstance = hInstance;
    wcx.hIcon = LoadIcon(hInstance, MAKEINTRESOURCE(IDR_ICO_MAIN));
    wcx.lpszClassName = _T("TrayIconClass");
    if (!RegisterClassEx(&wcx))
        return 0;

    HWND hWnd = CreateWindowExW(
        0, L"TrayIconClass", L"", 0,
        0, 0, 0, 0,
        HWND_MESSAGE, NULL, hInstance, NULL
    );
    icon_data.cbSize = sizeof(icon_data);
    icon_data.hWnd = hWnd;
    icon_data.uID = 1;
    icon_data.uFlags = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    icon_data.uCallbackMessage = WM_APP + 1;
    icon_data.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wcscpy_s(icon_data.szTip, ARRAYSIZE(icon_data.szTip), L"WinTempDaemon");

    Shell_NotifyIconW(NIM_ADD,&icon_data);

    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    //Sleep(5000);

    Shell_NotifyIconW(NIM_DELETE,&icon_data);
    return 0;
}