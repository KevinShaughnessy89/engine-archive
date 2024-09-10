#pragma once

#include <any>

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

class EventManager {

    public:
        std::unordered_map<EventType, std::vector<std::function<void(const Event&)>>> subscribers;
        void subscribe(EventType type, std::function<void(const Event&)> subscriber) {
            subscribers[type].push_back(std::move(subscriber));
        }
        void unsubscribe(EventType type, const std::function<void(const Event&)>& subscriber) {
            auto& eventListeners = subscribers[type];
            eventListeners.erase(std::remove_if(eventListeners.begin(), eventListeners.end(), 
            [&subscriber](const auto& func) {
                return func.target_type() == subscriber.target_type();
            }), eventListeners.end()
            );
        }
        void publish(const Event& event) {
            for (const auto& subscriber : subscribers[event.type]) {
                subscriber(event);
            }
        }
};