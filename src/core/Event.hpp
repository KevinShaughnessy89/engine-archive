#pragma once
#include "core/PrecompiledHeader.hpp"
#include "EventType.hpp"
#include "collision/ContactManifold.hpp"

using EventData = std::variant<std::shared_ptr<StaticGeometrySource>>;

class Event {
    public:
        EventType type;
        std::vector<EventData> data;

        Event(EventType t, EventData data) : type(t), data({data}) {}
}