#pragma once

#include <windows.h>
#include <functional>

class MouseHook
{
public:
    MouseHook();
    ~MouseHook();

    void StartListening();
    void StopListening();

    void StartRecording();
    void StopRecording();

    void SetRecordCallback(std::function<void(WPARAM, LPARAM)> callback);

private:
    static LRESULT CALLBACK LowLevelMouseProc(int nCode, WPARAM wParam, LPARAM lParam);
    static MouseHook* s_instance;

    HHOOK m_hMouseHook;
    std::function<void(WPARAM, LPARAM)> m_recordCallback;
    bool m_isRecording;
};