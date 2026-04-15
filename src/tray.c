/*
 * MyTrayApp - Windows 시스템 트레이(메뉴바) 아이콘 뼈대.
 *
 * 좌클릭  : on_action() 훅 실행
 * 우클릭  : 컨텍스트 메뉴 (상태, 실행, 활성화 토글, 알림 테스트, 종료)
 * NIF_INFO: 풍선 알림
 *
 * Build (Developer Command Prompt):
 *   nmake
 */

#ifndef UNICODE
#define UNICODE
#endif
#ifndef _UNICODE
#define _UNICODE
#endif

#include <windows.h>
#include <shellapi.h>
#include <strsafe.h>

#include "resource.h"

#define WM_TRAYICON     (WM_APP + 1)
#define TRAY_UID        1

static const wchar_t kClassName[] = L"MyTrayAppWndClass";
static const wchar_t kAppName[]   = L"MyTrayApp";

static HINSTANCE        g_hInst  = NULL;
static HWND             g_hWnd   = NULL;
static NOTIFYICONDATAW  g_nid    = {0};
static BOOL             g_active = TRUE;

/* ------------------------------------------------------------------ */
/* 사용자 훅 — 여기를 바꿔서 원하는 동작을 붙이세요.                  */
/* ------------------------------------------------------------------ */
static void on_action(void);
static void on_toggle(BOOL active);

/* ------------------------------------------------------------------ */
/* 내부 유틸                                                          */
/* ------------------------------------------------------------------ */
static void tray_update_tooltip(void);
static void tray_show_balloon(const wchar_t *title, const wchar_t *message);
static void tray_show_menu(HWND hwnd);

static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam);

/* ================================================================== */
/* WinMain                                                            */
/* ================================================================== */
int WINAPI wWinMain(HINSTANCE hInstance,
                    HINSTANCE hPrevInstance,
                    PWSTR     pCmdLine,
                    int       nCmdShow)
{
    (void)hPrevInstance;
    (void)pCmdLine;
    (void)nCmdShow;

    g_hInst = hInstance;

    WNDCLASSEXW wc = {0};
    wc.cbSize        = sizeof(wc);
    wc.lpfnWndProc   = WndProc;
    wc.hInstance     = hInstance;
    wc.lpszClassName = kClassName;
    wc.hIcon         = LoadIconW(hInstance, MAKEINTRESOURCEW(IDI_APPICON));
    if (!wc.hIcon) {
        wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    }
    if (!RegisterClassExW(&wc)) {
        MessageBoxW(NULL, L"RegisterClassEx failed.", kAppName, MB_ICONERROR);
        return 1;
    }

    /* 메시지 전용 숨김 윈도우 — UI 없이 WM_TRAYICON 콜백만 받는다. */
    g_hWnd = CreateWindowExW(0,
                             kClassName,
                             kAppName,
                             0,
                             0, 0, 0, 0,
                             HWND_MESSAGE,
                             NULL,
                             hInstance,
                             NULL);
    if (!g_hWnd) {
        MessageBoxW(NULL, L"CreateWindowEx failed.", kAppName, MB_ICONERROR);
        return 1;
    }

    /* 트레이 아이콘 등록 */
    g_nid.cbSize           = sizeof(g_nid);
    g_nid.hWnd             = g_hWnd;
    g_nid.uID              = TRAY_UID;
    g_nid.uFlags           = NIF_ICON | NIF_MESSAGE | NIF_TIP;
    g_nid.uCallbackMessage = WM_TRAYICON;
    g_nid.hIcon            = wc.hIcon;
    StringCchCopyW(g_nid.szTip, ARRAYSIZE(g_nid.szTip), L"MyTrayApp (ON)");

    if (!Shell_NotifyIconW(NIM_ADD, &g_nid)) {
        MessageBoxW(NULL, L"Shell_NotifyIcon(NIM_ADD) failed.",
                    kAppName, MB_ICONERROR);
        return 1;
    }

    /* Vista+ 안정성: NIM_SETVERSION 4로 설정 */
    g_nid.uVersion = NOTIFYICON_VERSION_4;
    Shell_NotifyIconW(NIM_SETVERSION, &g_nid);

    /* 메시지 루프 */
    MSG msg;
    while (GetMessageW(&msg, NULL, 0, 0) > 0) {
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }

    return (int)msg.wParam;
}

/* ================================================================== */
/* WndProc                                                            */
/* ================================================================== */
static LRESULT CALLBACK WndProc(HWND hwnd, UINT msg,
                                WPARAM wParam, LPARAM lParam)
{
    switch (msg) {
    case WM_TRAYICON:
        switch (LOWORD(lParam)) {
        case WM_LBUTTONUP:
            on_action();
            return 0;

        case WM_RBUTTONUP:
        case WM_CONTEXTMENU:
            tray_show_menu(hwnd);
            return 0;

        default:
            break;
        }
        return 0;

    case WM_COMMAND:
        switch (LOWORD(wParam)) {
        case IDM_ACTION:
            on_action();
            return 0;

        case IDM_TOGGLE:
            g_active = !g_active;
            on_toggle(g_active);
            tray_update_tooltip();
            return 0;

        case IDM_NOTIFY:
            tray_show_balloon(kAppName, L"안녕하세요!");
            return 0;

        case IDM_QUIT:
            DestroyWindow(hwnd);
            return 0;

        default:
            break;
        }
        return 0;

    case WM_DESTROY:
        Shell_NotifyIconW(NIM_DELETE, &g_nid);
        PostQuitMessage(0);
        return 0;

    default:
        break;
    }
    return DefWindowProcW(hwnd, msg, wParam, lParam);
}

/* ================================================================== */
/* 내부 구현                                                          */
/* ================================================================== */
static void tray_update_tooltip(void)
{
    g_nid.uFlags = NIF_TIP;
    StringCchPrintfW(g_nid.szTip, ARRAYSIZE(g_nid.szTip),
                     L"MyTrayApp (%s)", g_active ? L"ON" : L"OFF");
    Shell_NotifyIconW(NIM_MODIFY, &g_nid);
}

static void tray_show_balloon(const wchar_t *title, const wchar_t *message)
{
    NOTIFYICONDATAW nid = g_nid;
    nid.uFlags      = NIF_INFO;
    nid.dwInfoFlags = NIIF_INFO;
    StringCchCopyW(nid.szInfoTitle, ARRAYSIZE(nid.szInfoTitle), title);
    StringCchCopyW(nid.szInfo,      ARRAYSIZE(nid.szInfo),      message);
    Shell_NotifyIconW(NIM_MODIFY, &nid);
}

static void tray_show_menu(HWND hwnd)
{
    HMENU hMenu = CreatePopupMenu();
    if (!hMenu) return;

    wchar_t status[64];
    StringCchPrintfW(status, ARRAYSIZE(status),
                     L"상태: %s", g_active ? L"ON" : L"OFF");

    AppendMenuW(hMenu, MF_STRING | MF_GRAYED, 0, status);
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING | MF_DEFAULT, IDM_ACTION, L"실행");
    AppendMenuW(hMenu,
                MF_STRING | (g_active ? MF_CHECKED : MF_UNCHECKED),
                IDM_TOGGLE, L"활성화");
    AppendMenuW(hMenu, MF_STRING, IDM_NOTIFY, L"알림 테스트");
    AppendMenuW(hMenu, MF_SEPARATOR, 0, NULL);
    AppendMenuW(hMenu, MF_STRING, IDM_QUIT, L"종료");

    /* 메뉴를 커서 위치에 팝업. 먼저 활성 윈도우로 만들어야
       포커스가 떠났을 때 메뉴가 자동으로 닫힌다 (Win32 관례). */
    POINT pt;
    GetCursorPos(&pt);
    SetForegroundWindow(hwnd);

    TrackPopupMenu(hMenu,
                   TPM_RIGHTBUTTON | TPM_BOTTOMALIGN,
                   pt.x, pt.y, 0, hwnd, NULL);

    PostMessageW(hwnd, WM_NULL, 0, 0);
    DestroyMenu(hMenu);
}

/* ================================================================== */
/* 사용자 훅 기본 구현 — 필요에 맞게 교체하세요.                      */
/* ================================================================== */
static void on_action(void)
{
    if (g_active) {
        tray_show_balloon(kAppName, L"실행 훅이 호출되었습니다.");
    } else {
        tray_show_balloon(kAppName, L"비활성 상태입니다.");
    }
}

static void on_toggle(BOOL active)
{
    tray_show_balloon(kAppName,
                      active ? L"활성화되었습니다." : L"비활성화되었습니다.");
}
