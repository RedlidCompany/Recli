#pragma once

#include <vector>
#include <thread>
#include <string>
#include "Script.h"
#include "KeyboardHook.h"
#include "MouseHook.h"
#include <chrono>

enum class ProgramState
{
    Idle,
    Recording,
    Paused,
    Playing,
    Looping
};

class ScriptManager
{
public:
    ScriptManager(KeyboardHook* keyboardHook, MouseHook* mouseHook);
    ~ScriptManager();

    ProgramState GetState() const;
    void StartRecording();
    void StopRecording();
    void PauseRecording();
    void CancelRecording();
    void PlayScriptFromFile(const std::wstring& filePath, bool loop = false);
    void StopPlayback();
    void SaveScriptToFile(const std::wstring& filePath);

    void RecordKeyEvent(WPARAM wParam, LPARAM lParam);
    void RecordMouseEvent(WPARAM wParam, LPARAM lParam);

private:
    ProgramState m_state;
    KeyboardHook* m_keyboardHook;
    MouseHook* m_mouseHook;

    std::vector<RecordedEvent> m_recordedEvents;
    std::chrono::steady_clock::time_point m_startTime;
    std::thread m_playbackThread;
    bool m_stopPlayback;

    void PlaybackThreadFunction(std::vector<RecordedEvent> eventsToPlay, bool loop);
    void PlayEvent(const RecordedEvent& event);
    void CleanupEvents(std::vector<RecordedEvent>& events);
};