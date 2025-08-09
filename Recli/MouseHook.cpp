#include "MouseHook.h"
#include <iostream>

MouseHook* MouseHook::s_instance = nullptr;

MouseHook::MouseHook()
    : m_hMouseHook(nullptr), m_isRecording(false)
{
    s_instance = this;
}

MouseHook::~MouseHook()
{
    StopListening();
}

void MouseHook::StartListening()
{
    if (!m_hMouseHook)
    {
        m_hMouseHook = SetWindowsHookEx(WH_MOUSE_LL, LowLevelMouseProc, GetModuleHandle(NULL), 0);
        if (!m_hMouseHook)
        {
            std::wcerr << L"Error: Failed to install mouse hook!" << std::endl;
        }
    }
}

void MouseHook::StopListening()
{
    if (m_hMouseHook)
    {
        UnhookWindowsHookEx(m_hMouseHook);
        m_hMouseHook = nullptr;
    }
}

void MouseHook::StartRecording()
{
    m_isRecording = true;
}

void MouseHook::StopRecording()
{
    m_isRecording = false;
}

void MouseHook::SetRecordCallback(std::function<void(WPARAM, LPARAM)> callback)
{
    m_recordCallback = callback;
}

LRESULT CALLBACK MouseHook::LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam)
{
    if (nCode == HC_ACTION && s_instance)
    {
        if (s_instance->m_isRecording)
        {
            if (s_instance->m_recordCallback)
            {
                s_instance->m_recordCallback(wParam, lParam);
            }
        }
    }
    return CallNextHookEx(s_instance ? s_instance->m_hMouseHook : NULL, nCode, wParam, lParam);
}