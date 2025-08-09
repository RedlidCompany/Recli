#pragma once

#include <windows.h>
#include <chrono>

enum class EventType
{
    Keyboard,
    Mouse
};

struct RecordedEvent
{
    EventType type;
    std::chrono::steady_clock::time_point timestamp;
    WPARAM wParam;
    union {
        KBDLLHOOKSTRUCT keyboardEvent;
        MSLLHOOKSTRUCT mouseEvent;
    } data;
};