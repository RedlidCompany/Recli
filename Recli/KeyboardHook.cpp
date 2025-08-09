#include "KeyboardHook.h"
#include <iostream>

KeyboardHook* KeyboardHook::s_instance = nullptr;

KeyboardHook::KeyboardHook()
    : m_hKeyboardHook(nullptr), m_isRecording(false),
    m_startKey(0), m_stopKey(0), m_cancelKey(0), m_pauseKey(0), m_loopStopKey(0)
{
    s_instance = this;
}

KeyboardHook::~KeyboardHook()
{
    StopListening();
}

void KeyboardHook::StartListening()
{
    if (!m_hKeyboardHook)
    {
        m_hKeyboardHook = SetWindowsHookEx(WH_KEYBOARD_LL, LowLevelKeyboardProc, GetModuleHandle(NULL), 0);
        if (!m_hKeyboardHook)
        {
            std::wcerr << L"Error: Failed to install keyboard hook!" << std::endl;
        }
    }
}

void KeyboardHook::StopListening()
{
    if (m_hKeyboardHook)
    {
        UnhookWindowsHookEx(m_hKeyboardHook);
        m_hKeyboardHook = nullptr;
    }
}

void KeyboardHook::StartRecording()
{
    m_isRecording = true;
}

void KeyboardHook::StopRecording()
{
    m_isRecording = false;
}

void KeyboardHook::SetRecordCallback(std::function<void(WPARAM, LPARAM)> callback)
{
    m_recordCallback = callback;
}

void KeyboardHook::SetStartKey(int vkCode) { m_startKey = vkCode; }
void KeyboardHook::SetStopKey(int vkCode) { m_stopKey = vkCode; }
void KeyboardHook::SetCancelKey(int vkCode) { m_cancelKey = vkCode; }
void KeyboardHook::SetPauseKey(int vkCode) { m_pauseKey = vkCode; }
void KeyboardHook::SetLoopStopKey(int vkCode) { m_loopStopKey = vkCode; }

void KeyboardHook::SetStartKeyCallback(std::function<void()> callback) { m_startKeyCallback = callback; }
void KeyboardHook::SetStopKeyCallback(std::function<void()> callback) { m_stopKeyCallback = callback; }
void KeyboardHook::SetCancelKeyCallback(std::function<void()> callback) { m_cancelKeyCallback = callback; }
void KeyboardHook::SetPauseKeyCallback(std::function<void()> callback) { m_pauseKeyCallback = callback; }
void KeyboardHook::SetLoopStopKeyCallback(std::function<void()> callback) { m_loopStopKeyCallback = callback; }

LRESULT CALLBACK KeyboardHook::LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && s_instance != nullptr)
    {
        PKBDLLHOOKSTRUCT p = (PKBDLLHOOKSTRUCT)lParam;
        bool isKeyDown = (wParam == WM_KEYDOWN || wParam == WM_SYSKEYDOWN);

        if (isKeyDown)
        {
            if (s_instance->m_startKeyCallback && p->vkCode == s_instance->m_startKey)
            {
                s_instance->m_startKeyCallback();
                return 1;
            }
            if (s_instance->m_stopKeyCallback && p->vkCode == s_instance->m_stopKey)
            {
                s_instance->m_stopKeyCallback();
                return 1;
            }
            if (s_instance->m_cancelKeyCallback && p->vkCode == s_instance->m_cancelKey)
            {
                s_instance->m_cancelKeyCallback();
                return 1;
            }
            if (s_instance->m_pauseKeyCallback && p->vkCode == s_instance->m_pauseKey)
            {
                s_instance->m_pauseKeyCallback();
                return 1;
            }
            if (s_instance->m_loopStopKeyCallback && p->vkCode == s_instance->m_loopStopKey)
            {
                s_instance->m_loopStopKeyCallback();
                return 1;
            }
        }

        if (s_instance->m_isRecording)
        {
            if (s_instance->m_recordCallback)
            {
                s_instance->m_recordCallback(wParam, lParam);
            }
        }
    }
    return CallNextHookEx(s_instance ? s_instance->m_hKeyboardHook : NULL, nCode, wParam, lParam);
}