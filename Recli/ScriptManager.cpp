#include "ScriptManager.h"
#include "KeyboardHook.h"
#include "MouseHook.h"
#include <iostream>
#include <fstream>
#include <thread>
#include <chrono>
#include <windows.h>
#include <sstream>

ScriptManager::ScriptManager(KeyboardHook* keyboardHook, MouseHook* mouseHook)
    : m_state(ProgramState::Idle), m_keyboardHook(keyboardHook), m_mouseHook(mouseHook), m_stopPlayback(false)
{
    if (m_keyboardHook)
    {
        m_keyboardHook->SetRecordCallback([this](WPARAM wParam, LPARAM lParam) { this->RecordKeyEvent(wParam, lParam); });
        m_keyboardHook->StartListening();
    }
    if (m_mouseHook)
    {
        m_mouseHook->SetRecordCallback([this](WPARAM wParam, LPARAM lParam) { this->RecordMouseEvent(wParam, lParam); });
        m_mouseHook->StartListening();
    }
}

ScriptManager::~ScriptManager()
{
    StopPlayback();
    CleanupEvents(m_recordedEvents);
    if (m_playbackThread.joinable())
    {
        m_playbackThread.join();
    }
}

ProgramState ScriptManager::GetState() const
{
    return m_state;
}

void ScriptManager::StartRecording()
{
    if (m_state == ProgramState::Idle)
    {
        m_state = ProgramState::Recording;
        CleanupEvents(m_recordedEvents);
        m_recordedEvents.clear();
        m_startTime = std::chrono::steady_clock::now();
        if (m_keyboardHook) m_keyboardHook->StartRecording();
        if (m_mouseHook) m_mouseHook->StartRecording();
        std::wcout << L"Recording started." << std::endl;
    }
}

void ScriptManager::StopRecording()
{
    if (m_state == ProgramState::Recording || m_state == ProgramState::Paused)
    {
        m_state = ProgramState::Idle;
        if (m_keyboardHook) m_keyboardHook->StopRecording();
        if (m_mouseHook) m_mouseHook->StopRecording();
        std::wcout << L"Recording stopped. Recorded " << m_recordedEvents.size() << " events." << std::endl;
    }
}

void ScriptManager::PauseRecording()
{
    if (m_state == ProgramState::Recording)
    {
        m_state = ProgramState::Paused;
        if (m_keyboardHook) m_keyboardHook->StopRecording();
        if (m_mouseHook) m_mouseHook->StopRecording();
        std::wcout << L"Recording paused." << std::endl;
    }
    else if (m_state == ProgramState::Paused)
    {
        m_state = ProgramState::Recording;
        if (m_keyboardHook) m_keyboardHook->StartRecording();
        if (m_mouseHook) m_mouseHook->StartRecording();
        std::wcout << L"Recording resumed." << std::endl;
    }
}

void ScriptManager::CancelRecording()
{
    if (m_state == ProgramState::Recording || m_state == ProgramState::Paused)
    {
        m_state = ProgramState::Idle;
        CleanupEvents(m_recordedEvents);
        m_recordedEvents.clear();
        if (m_keyboardHook) m_keyboardHook->StopRecording();
        if (m_mouseHook) m_mouseHook->StopRecording();
        std::wcout << L"Recording cancelled." << std::endl;
    }
}

void ScriptManager::RecordKeyEvent(WPARAM wParam, LPARAM lParam)
{
    if (m_state == ProgramState::Recording)
    {
        KBDLLHOOKSTRUCT* pKeyData = (KBDLLHOOKSTRUCT*)lParam;
        auto now = std::chrono::steady_clock::now();
        RecordedEvent event;
        event.type = EventType::Keyboard;
        event.timestamp = now;
        event.wParam = wParam;
        event.data.keyboardEvent = *pKeyData;
        m_recordedEvents.push_back(event);
    }
}

void ScriptManager::RecordMouseEvent(WPARAM wParam, LPARAM lParam)
{
    if (m_state == ProgramState::Recording)
    {
        auto now = std::chrono::steady_clock::now();
        RecordedEvent event;
        event.type = EventType::Mouse;
        event.timestamp = now;
        event.wParam = wParam;
        event.data.mouseEvent = *((MSLLHOOKSTRUCT*)lParam);
        m_recordedEvents.push_back(event);
    }
}

void ScriptManager::SaveScriptToFile(const std::wstring& filePath)
{
    std::wofstream file(filePath);
    if (!file.is_open())
    {
        std::wcerr << L"Error: could not open file for writing." << std::endl;
        return;
    }
    file << L"Recli Script Format 1.0\n";
    file << L"Total Events: " << m_recordedEvents.size() << L"\n";
    file << L"----\n";
    std::chrono::steady_clock::time_point firstTimestamp = m_recordedEvents.empty() ?
        std::chrono::steady_clock::now() : m_recordedEvents.front().timestamp;
    for (const auto& event : m_recordedEvents)
    {
        auto relativeTime = std::chrono::duration_cast<std::chrono::milliseconds>(event.timestamp - firstTimestamp);
        file << L"Event Type: " << (event.type == EventType::Keyboard ? L"Keyboard" : L"Mouse") << L"\n";
        file << L"Timestamp: " << relativeTime.count() << L"ms\n";
        file << L"  wParam: " << event.wParam << L"\n";
        if (event.type == EventType::Keyboard)
        {
            file << L"  vkCode: " << event.data.keyboardEvent.vkCode << L"\n";
            file << L"  scanCode: " << event.data.keyboardEvent.scanCode << L"\n";
            file << L"  flags: " << event.data.keyboardEvent.flags << L"\n";
        }
        else
        {
            file << L"  x: " << event.data.mouseEvent.pt.x << L"\n";
            file << L"  y: " << event.data.mouseEvent.pt.y << L"\n";
            file << L"  mouseData: " << event.data.mouseEvent.mouseData << L"\n";
            file << L"  flags: " << event.data.mouseEvent.flags << L"\n";
        }
        file << L"----\n";
    }
    file.close();
    CleanupEvents(m_recordedEvents);
    m_recordedEvents.clear();
    std::wcout << L"Script saved to: " << filePath << std::endl;
}

void ScriptManager::PlayScriptFromFile(const std::wstring& filePath, bool loop)
{
    std::wifstream file(filePath);
    if (!file.is_open())
    {
        std::wcerr << L"Error: could not open file for reading." << std::endl;
        return;
    }
    std::wcout << L"Starting playback of " << filePath << (loop ? L" (Looping)" : L"") << std::endl;
    std::wstring line;
    std::vector<RecordedEvent> eventsToPlay;
    std::getline(file, line);
    std::getline(file, line);
    std::getline(file, line);

    while (std::getline(file, line))
    {
        if (line.empty() || line.find(L"----") != std::wstring::npos) continue;
        RecordedEvent event;
        std::wstring eventTypeStr;
        std::wistringstream eventTypeStream(line);
        eventTypeStream.ignore(12);
        eventTypeStream >> eventTypeStr;
        if (eventTypeStr == L"Keyboard") event.type = EventType::Keyboard;
        else event.type = EventType::Mouse;
        std::getline(file, line);
        std::wistringstream timestampStream(line.substr(11));
        long long timestamp;
        timestampStream >> timestamp;
        event.timestamp = std::chrono::steady_clock::time_point() + std::chrono::milliseconds(timestamp);
        std::getline(file, line);
        std::wistringstream(line.substr(9)) >> event.wParam;
        if (event.type == EventType::Keyboard)
        {
            std::getline(file, line);
            std::wistringstream(line.substr(9)) >> event.data.keyboardEvent.vkCode;
            std::getline(file, line);
            std::wistringstream(line.substr(11)) >> event.data.keyboardEvent.scanCode;
            std::getline(file, line);
            std::wistringstream(line.substr(8)) >> event.data.keyboardEvent.flags;
        }
        else
        {
            std::getline(file, line);
            std::wistringstream(line.substr(4)) >> event.data.mouseEvent.pt.x;
            std::getline(file, line);
            std::wistringstream(line.substr(4)) >> event.data.mouseEvent.pt.y;
            std::getline(file, line);
            std::wistringstream(line.substr(12)) >> event.data.mouseEvent.mouseData;
            std::getline(file, line);
            std::wistringstream(line.substr(8)) >> event.data.mouseEvent.flags;
        }
        eventsToPlay.push_back(event);
    }
    file.close();
    StopPlayback();
    m_state = loop ? ProgramState::Looping : ProgramState::Playing;
    m_stopPlayback = false;
    m_playbackThread = std::thread(&ScriptManager::PlaybackThreadFunction, this, std::move(eventsToPlay), loop);
}

void ScriptManager::StopPlayback()
{
    m_stopPlayback = true;
    if (m_playbackThread.joinable())
    {
        m_playbackThread.join();
    }
    m_state = ProgramState::Idle;
    std::wcout << L"Playback stopped." << std::endl;
}

void ScriptManager::PlaybackThreadFunction(std::vector<RecordedEvent> eventsToPlay, bool loop)
{
    do
    {
        if (eventsToPlay.empty()) {
            std::wcout << L"Playback finished. No events to play." << std::endl;
            break;
        }
        std::chrono::steady_clock::time_point playbackStartTime = std::chrono::steady_clock::now();
        std::chrono::steady_clock::time_point firstEventTimestamp = eventsToPlay.front().timestamp;
        for (const auto& event : eventsToPlay)
        {
            if (m_stopPlayback) {
                break;
            }
            auto relativeTime = std::chrono::duration_cast<std::chrono::milliseconds>(event.timestamp - firstEventTimestamp);
            auto elapsedPlaybackTime = std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::steady_clock::now() - playbackStartTime);
            if (relativeTime > elapsedPlaybackTime) {
                std::this_thread::sleep_for(relativeTime - elapsedPlaybackTime);
            }
            if (m_stopPlayback) {
                break;
            }
            PlayEvent(event);
        }
    } while (loop && !m_stopPlayback);
    m_state = ProgramState::Idle;
    std::wcout << L"Playback finished." << std::endl;
}

void ScriptManager::PlayEvent(const RecordedEvent& event)
{
    INPUT input;
    ZeroMemory(&input, sizeof(input));

    // Імплементація для відтворення клавіатурних подій
    if (event.type == EventType::Keyboard)
    {
        input.type = INPUT_KEYBOARD;
        input.ki.wScan = event.data.keyboardEvent.scanCode;
        input.ki.dwFlags = KEYEVENTF_SCANCODE;

        // Перевіряємо, чи була натиснута клавіша "розширеної" клавіатури (наприклад, NumPad Enter)
        if (event.data.keyboardEvent.flags & LLKHF_EXTENDED)
        {
            input.ki.dwFlags |= KEYEVENTF_EXTENDEDKEY;
        }

        if (event.wParam == WM_KEYUP || event.wParam == WM_SYSKEYUP)
        {
            input.ki.dwFlags |= KEYEVENTF_KEYUP;
        }

        SendInput(1, &input, sizeof(INPUT));
    }
    else // Для подій миші
    {
        input.type = INPUT_MOUSE;
        input.mi.dwFlags = MOUSEEVENTF_ABSOLUTE | MOUSEEVENTF_VIRTUALDESK;
        input.mi.dx = (LONG)((double)event.data.mouseEvent.pt.x / GetSystemMetrics(SM_CXSCREEN) * 65535);
        input.mi.dy = (LONG)((double)event.data.mouseEvent.pt.y / GetSystemMetrics(SM_CYSCREEN) * 65535);
        switch (event.wParam)
        {
        case WM_MOUSEMOVE:
            input.mi.dwFlags |= MOUSEEVENTF_MOVE;
            break;
        case WM_LBUTTONDOWN:
            input.mi.dwFlags |= MOUSEEVENTF_LEFTDOWN;
            break;
        case WM_LBUTTONUP:
            input.mi.dwFlags |= MOUSEEVENTF_LEFTUP;
            break;
        case WM_RBUTTONDOWN:
            input.mi.dwFlags |= MOUSEEVENTF_RIGHTDOWN;
            break;
        case WM_RBUTTONUP:
            input.mi.dwFlags |= MOUSEEVENTF_RIGHTUP;
            break;
        case WM_MBUTTONDOWN:
            input.mi.dwFlags |= MOUSEEVENTF_MIDDLEDOWN;
            break;
        case WM_MBUTTONUP:
            input.mi.dwFlags |= MOUSEEVENTF_MIDDLEUP;
            break;
        case WM_MOUSEWHEEL:
            input.mi.dwFlags |= MOUSEEVENTF_WHEEL;
            input.mi.mouseData = event.data.mouseEvent.mouseData;
            break;
        }
        SendInput(1, &input, sizeof(INPUT));
    }
}

void ScriptManager::CleanupEvents(std::vector<RecordedEvent>& events) {}