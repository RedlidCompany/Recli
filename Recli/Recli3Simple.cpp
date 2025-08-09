#include <windows.h>
#include "KeyboardHook.h"
#include "MouseHook.h"
#include "MainView.h"
#include "ScriptManager.h"

HWND g_hWnd;
const wchar_t g_szClassName[] = L"RecliWindowClass";
MainView* g_mainView = nullptr;
ScriptManager* g_scriptManager = nullptr;
KeyboardHook* g_keyboardHook = nullptr;
MouseHook* g_mouseHook = nullptr;

LRESULT CALLBACK WndProc(HWND hwnd, UINT msg, WPARAM wParam, LPARAM lParam)
{
    switch (msg)
    {
    case WM_CREATE:
        g_keyboardHook = new KeyboardHook();
        g_mouseHook = new MouseHook();
        g_scriptManager = new ScriptManager(g_keyboardHook, g_mouseHook);
        g_mainView = new MainView(hwnd, GetModuleHandle(NULL), g_scriptManager, g_keyboardHook);
        g_mainView->CreateButtons();
        break;
    case WM_COMMAND:
        if (g_mainView)
        {
            g_mainView->HandleButtonMessage((HWND)lParam);
        }
        break;
    case WM_CLOSE:
        DestroyWindow(hwnd);
        break;
    case WM_DESTROY:
        delete g_mainView;
        g_mainView = nullptr;
        delete g_scriptManager;
        g_scriptManager = nullptr;
        delete g_keyboardHook;
        g_keyboardHook = nullptr;
        delete g_mouseHook;
        g_mouseHook = nullptr;
        PostQuitMessage(0);
        break;
    default:
        return DefWindowProc(hwnd, msg, wParam, lParam);
    }
    return 0;
}

int WINAPI WinMain(HINSTANCE hInstance, HINSTANCE hPrevInstance, LPSTR lpCmdLine, int nCmdShow)
{
    WNDCLASSEX wc;
    HWND hwnd;
    MSG Msg;

    wc.cbSize = sizeof(WNDCLASSEX);
    wc.style = 0;
    wc.lpfnWndProc = WndProc;
    wc.cbClsExtra = 0;
    wc.cbWndExtra = 0;
    wc.hInstance = hInstance;
    wc.hIcon = LoadIcon(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursor(NULL, IDC_ARROW);
    wc.hbrBackground = (HBRUSH)(COLOR_WINDOW + 1);
    wc.lpszMenuName = NULL;
    wc.lpszClassName = g_szClassName;
    wc.hIconSm = LoadIcon(NULL, IDI_APPLICATION);

    if (!RegisterClassEx(&wc))
    {
        MessageBox(NULL, L"Window Registration Failed!", L"Error!", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    hwnd = CreateWindowEx(
        WS_EX_CLIENTEDGE,
        g_szClassName,
        L"Recli",
        WS_OVERLAPPEDWINDOW,
        CW_USEDEFAULT, CW_USEDEFAULT, 350, 280,
        NULL, NULL, hInstance, NULL);

    if (hwnd == NULL)
    {
        MessageBox(NULL, L"Window Creation Failed!", L"Error!", MB_ICONEXCLAMATION | MB_OK);
        return 0;
    }

    g_hWnd = hwnd;

    ShowWindow(hwnd, nCmdShow);
    UpdateWindow(hwnd);

    while (GetMessage(&Msg, NULL, 0, 0) > 0)
    {
        TranslateMessage(&Msg);
        DispatchMessage(&Msg);
    }

    return (int)Msg.wParam;
}