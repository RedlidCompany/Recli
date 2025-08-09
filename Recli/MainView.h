#pragma once

#include <windows.h>
#include "ScriptManager.h"
#include "KeyboardHook.h"

class MainView
{
public:
    MainView(HWND parentWindow, HINSTANCE hInstance, ScriptManager* scriptManager, KeyboardHook* keyboardHook);
    ~MainView();

    void CreateButtons();
    void HandleButtonMessage(HWND buttonHandle);
    void UpdateButtonStates();
    void UpdateHotkeys(int startKey, int stopKey, int cancelKey, int pauseKey, int loopStopKey);

private:
    HWND m_parentWindow;
    HINSTANCE m_hInstance;
    ScriptManager* m_scriptManager;
    KeyboardHook* m_keyboardHook;

    HWND m_startButton;
    HWND m_stopButton;
    HWND m_cancelButton;
    HWND m_pauseButton;
    HWND m_myScriptsButton;
    HWND m_loopScriptsButton;

    int m_startKey;
    int m_stopKey;
    int m_cancelKey;
    int m_pauseKey;
    int m_loopStopKey;

    void CreateButton(HWND& buttonHandle, const wchar_t* text, int x, int y, int width, int height, int id);
    void SetButtonText(HWND button, const wchar_t* text);

    void HandleStartHotkeyPressed();
    void HandleStopHotkeyPressed();
    void HandleCancelHotkeyPressed();
    void HandlePauseHotkeyPressed();
    void HandleLoopStopHotkeyPressed();
    void OpenSaveFileDialog();
    void OpenPlayFileDialog(bool loop = false);
};