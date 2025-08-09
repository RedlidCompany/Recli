#pragma once

#include <windows.h>
#include <functional>

class KeyboardHook
{
public:
    KeyboardHook();
    ~KeyboardHook();

    void StartListening();
    void StopListening();

    void StartRecording();
    void StopRecording();

    void SetRecordCallback(std::function<void(WPARAM, LPARAM)> callback);

    void SetStartKey(int vkCode);
    void SetStopKey(int vkCode);
    void SetCancelKey(int vkCode);
    void SetPauseKey(int vkCode);
    void SetLoopStopKey(int vkCode);

    void SetStartKeyCallback(std::function<void()> callback);
    void SetStopKeyCallback(std::function<void()> callback);
    void SetCancelKeyCallback(std::function<void()> callback);
    void SetPauseKeyCallback(std::function<void()> callback);
    void SetLoopStopKeyCallback(std::function<void()> callback);

private:
    static LRESULT CALLBACK LowLevelKeyboardProc(int nCode, WPARAM wParam, LPARAM lParam);
    static KeyboardHook* s_instance;

    HHOOK m_hKeyboardHook;
    bool m_isRecording;
    std::function<void(WPARAM, LPARAM)> m_recordCallback;

    int m_startKey;
    int m_stopKey;
    int m_cancelKey;
    int m_pauseKey;
    int m_loopStopKey;

    std::function<void()> m_startKeyCallback;
    std::function<void()> m_stopKeyCallback;
    std::function<void()> m_cancelKeyCallback;
    std::function<void()> m_pauseKeyCallback;
    std::function<void()> m_loopStopKeyCallback;
};