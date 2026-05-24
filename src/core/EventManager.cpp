#pragma once
#include "core/PrecompiledHeader.hpp"



enum class EventType {
    Collision,
    KeyPress
};

class Event {
    public:
        EventType type;
        std::unordered_map<std::string, std::any> data;

        Event(EventType t, std::unordered_map<std::string, std::any> d = {}) : 
        type(t), data(std::move(d)) {}
};
