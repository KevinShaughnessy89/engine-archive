#pragma once
#include "core/PrecompiledHeader.hpp"
#include "EventType.hpp"

class Event;

class Subscription {
    public:
        std::function<void(const Event&)> callback;

        // move semantics? Might introduce an error, maybe
        Subscription(std::function<void(const Event&)> cb) : callback(std::move(cb)) {}

        void invoke(const Event& event) const {
            callback(event);
        }

        bool operator==(const Subscription& other) const {
            return callback == other.callback;
        }
};
