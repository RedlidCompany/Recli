#include "MainView.h"
#include <commdlg.h>
#include <vector>

#define IDC_START_BUTTON        1001
#define IDC_STOP_BUTTON         1002
#define IDC_CANCEL_BUTTON       1003
#define IDC_PAUSE_BUTTON        1004
#define IDC_MYSCRIPTS_BUTTON    1005
#define IDC_LOOPSCRIPTS_BUTTON  1006

MainView::MainView(HWND parentWindow, HINSTANCE hInstance, ScriptManager* scriptManager, KeyboardHook* keyboardHook)
    : m_parentWindow(parentWindow), m_hInstance(hInstance), m_scriptManager(scriptManager), m_keyboardHook(keyboardHook)
{
    m_startButton = nullptr;
    m_stopButton = nullptr;
    m_cancelButton = nullptr;
    m_pauseButton = nullptr;
    m_myScriptsButton = nullptr;
    m_loopScriptsButton = nullptr;

    m_startKey = VK_F1;
    m_stopKey = VK_F2;
    m_cancelKey = VK_F3;
    m_pauseKey = VK_F4;
    m_loopStopKey = VK_F5;

    if (m_keyboardHook)
    {
        m_keyboardHook->SetStartKeyCallback([this]() { this->HandleStartHotkeyPressed(); });
        m_keyboardHook->SetStopKeyCallback([this]() { this->HandleStopHotkeyPressed(); });
        m_keyboardHook->SetCancelKeyCallback([this]() { this->HandleCancelHotkeyPressed(); });
        m_keyboardHook->SetPauseKeyCallback([this]() { this->HandlePauseHotkeyPressed(); });
        m_keyboardHook->SetLoopStopKeyCallback([this]() { this->HandleLoopStopHotkeyPressed(); });

        m_keyboardHook->SetStartKey(m_startKey);
        m_keyboardHook->SetStopKey(m_stopKey);
        m_keyboardHook->SetCancelKey(m_cancelKey);
        m_keyboardHook->SetPauseKey(m_pauseKey);
        m_keyboardHook->SetLoopStopKey(m_loopStopKey);
        m_keyboardHook->StartListening();
    }
}

MainView::~MainView()
{
    if (m_keyboardHook)
    {
        m_keyboardHook->StopListening();
    }
}

void MainView::CreateButtons()
{
    CreateButton(m_startButton, L"Start (F1)", 10, 10, 150, 30, IDC_START_BUTTON);
    CreateButton(m_stopButton, L"Stop (F2)", 10, 50, 150, 30, IDC_STOP_BUTTON);
    CreateButton(m_cancelButton, L"Cancel (F3)", 10, 90, 150, 30, IDC_CANCEL_BUTTON);
    CreateButton(m_pauseButton, L"Pause (F4)", 10, 130, 150, 30, IDC_PAUSE_BUTTON);
    CreateButton(m_myScriptsButton, L"Play Script", 10, 200, 150, 30, IDC_MYSCRIPTS_BUTTON);
    CreateButton(m_loopScriptsButton, L"Play Loop (F5)", 170, 200, 150, 30, IDC_LOOPSCRIPTS_BUTTON);
}

void MainView::CreateButton(HWND& buttonHandle, const wchar_t* text, int x, int y, int width, int height, int id)
{
    buttonHandle = CreateWindow(
        L"BUTTON",
        text,
        WS_TABSTOP | WS_VISIBLE | WS_CHILD | BS_DEFPUSHBUTTON,
        x, y, width, height,
        m_parentWindow,
        reinterpret_cast<HMENU>(static_cast<UINT_PTR>(id)),
        m_hInstance,
        NULL);
}

void MainView::SetButtonText(HWND button, const wchar_t* text)
{
    SendMessage(button, WM_SETTEXT, 0, reinterpret_cast<LPARAM>(text));
}

void MainView::HandleButtonMessage(HWND buttonHandle)
{
    if (buttonHandle == m_startButton)
    {
        if (m_scriptManager && m_scriptManager->GetState() == ProgramState::Idle)
        {
            m_scriptManager->StartRecording();
        }
        UpdateButtonStates();
    }
    else if (buttonHandle == m_stopButton)
    {
        if (m_scriptManager && (m_scriptManager->GetState() == ProgramState::Recording || m_scriptManager->GetState() == ProgramState::Paused))
        {
            m_scriptManager->StopRecording();
            OpenSaveFileDialog();
        }
        UpdateButtonStates();
    }
    else if (buttonHandle == m_cancelButton)
    {
        if (m_scriptManager && (m_scriptManager->GetState() == ProgramState::Recording || m_scriptManager->GetState() == ProgramState::Paused))
        {
            m_scriptManager->CancelRecording();
        }
        UpdateButtonStates();
    }
    else if (buttonHandle == m_pauseButton)
    {
        if (m_scriptManager && (m_scriptManager->GetState() == ProgramState::Recording || m_scriptManager->GetState() == ProgramState::Paused))
        {
            m_scriptManager->PauseRecording();
        }
        UpdateButtonStates();
    }
    else if (buttonHandle == m_myScriptsButton)
    {
        OpenPlayFileDialog();
    }
    else if (buttonHandle == m_loopScriptsButton)
    {
        OpenPlayFileDialog(true);
    }
}

void MainView::UpdateButtonStates()
{
    if (!m_scriptManager)
    {
        return;
    }

    ProgramState state = m_scriptManager->GetState();

    switch (state)
    {
    case ProgramState::Idle:
        SetButtonText(m_startButton, L"Start (F1)");
        EnableWindow(m_startButton, TRUE);
        EnableWindow(m_stopButton, FALSE);
        EnableWindow(m_cancelButton, FALSE);
        EnableWindow(m_pauseButton, FALSE);
        EnableWindow(m_myScriptsButton, TRUE);
        EnableWindow(m_loopScriptsButton, TRUE);
        break;
    case ProgramState::Recording:
        SetButtonText(m_startButton, L"Recording...");
        EnableWindow(m_startButton, FALSE);
        EnableWindow(m_stopButton, TRUE);
        EnableWindow(m_cancelButton, TRUE);
        EnableWindow(m_pauseButton, TRUE);
        EnableWindow(m_myScriptsButton, FALSE);
        EnableWindow(m_loopScriptsButton, FALSE);
        break;
    case ProgramState::Paused:
        SetButtonText(m_startButton, L"Paused");
        EnableWindow(m_startButton, FALSE);
        EnableWindow(m_stopButton, TRUE);
        EnableWindow(m_cancelButton, TRUE);
        EnableWindow(m_pauseButton, TRUE);
        EnableWindow(m_myScriptsButton, FALSE);
        EnableWindow(m_loopScriptsButton, FALSE);
        break;
    case ProgramState::Playing:
        SetButtonText(m_startButton, L"Playing...");
        EnableWindow(m_startButton, FALSE);
        EnableWindow(m_stopButton, FALSE);
        EnableWindow(m_cancelButton, FALSE);
        EnableWindow(m_pauseButton, FALSE);
        EnableWindow(m_myScriptsButton, FALSE);
        EnableWindow(m_loopScriptsButton, FALSE);
        break;
    case ProgramState::Looping:
        SetButtonText(m_startButton, L"Looping...");
        EnableWindow(m_startButton, FALSE);
        EnableWindow(m_stopButton, FALSE);
        EnableWindow(m_cancelButton, FALSE);
        EnableWindow(m_pauseButton, FALSE);
        EnableWindow(m_myScriptsButton, FALSE);
        EnableWindow(m_loopScriptsButton, FALSE);
        break;
    }
}

void MainView::UpdateHotkeys(int startKey, int stopKey, int cancelKey, int pauseKey, int loopStopKey)
{
}

void MainView::HandleStartHotkeyPressed()
{
    if (m_scriptManager && m_scriptManager->GetState() == ProgramState::Idle)
    {
        m_scriptManager->StartRecording();
        UpdateButtonStates();
    }
}

void MainView::HandleStopHotkeyPressed()
{
    if (m_scriptManager && (m_scriptManager->GetState() == ProgramState::Recording || m_scriptManager->GetState() == ProgramState::Paused))
    {
        m_scriptManager->StopRecording();
        UpdateButtonStates();
        OpenSaveFileDialog();
    }
}

void MainView::HandleCancelHotkeyPressed()
{
    if (m_scriptManager && (m_scriptManager->GetState() == ProgramState::Recording || m_scriptManager->GetState() == ProgramState::Paused))
    {
        m_scriptManager->CancelRecording();
        UpdateButtonStates();
    }
}

void MainView::HandlePauseHotkeyPressed()
{
    if (m_scriptManager && (m_scriptManager->GetState() == ProgramState::Recording || m_scriptManager->GetState() == ProgramState::Paused))
    {
        m_scriptManager->PauseRecording();
        UpdateButtonStates();
    }
}

void MainView::HandleLoopStopHotkeyPressed()
{
    if (m_scriptManager && (m_scriptManager->GetState() == ProgramState::Playing || m_scriptManager->GetState() == ProgramState::Looping))
    {
        m_scriptManager->StopPlayback();
        UpdateButtonStates();
    }
}

void MainView::OpenSaveFileDialog()
{
    OPENFILENAME ofn;
    wchar_t szFile[260] = { 0 };

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = m_parentWindow;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
    ofn.lpstrFilter = L"Recli Scripts (*.recli)\0*.recli\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_OVERWRITEPROMPT;
    ofn.lpstrDefExt = L"recli";

    if (GetSaveFileName(&ofn) == TRUE)
    {
        std::wstring filePath = szFile;
        m_scriptManager->SaveScriptToFile(filePath);
    }
    else
    {
        m_scriptManager->CancelRecording();
    }
}

void MainView::OpenPlayFileDialog(bool loop)
{
    OPENFILENAME ofn;
    wchar_t szFile[260] = { 0 };

    ZeroMemory(&ofn, sizeof(ofn));
    ofn.lStructSize = sizeof(ofn);
    ofn.hwndOwner = m_parentWindow;
    ofn.lpstrFile = szFile;
    ofn.nMaxFile = sizeof(szFile) / sizeof(wchar_t);
    ofn.lpstrFilter = L"Recli Scripts (*.recli)\0*.recli\0All Files (*.*)\0*.*\0";
    ofn.nFilterIndex = 1;
    ofn.Flags = OFN_PATHMUSTEXIST | OFN_FILEMUSTEXIST;

    if (GetOpenFileName(&ofn) == TRUE)
    {
        std::wstring filePath = szFile;
        m_scriptManager->PlayScriptFromFile(filePath, loop);
    }
    else
    {
        UpdateButtonStates();
    }
}