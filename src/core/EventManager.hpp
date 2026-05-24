#pragma once
#include "core/PrecompiledHeader.hpp"


#include "core/Subscription.hpp"
#include "core/Event.hpp"

class EventManager {
public:
    template<class T>
    void subscribe(EventType type, T* instance, void (T::*memberFunction)(const Event&)) {
        auto rawCallback = [](void* inst, const Event& event, void* func) {
            T* typedInst = static_cast<T*>(inst);
            auto typedFunc = reinterpret_cast<void (T::*)(const Event&)>(func);
            (typedInst->*typedFunc)(event);
        };

        subscribers[type].emplace_back(
            instance, 
            reinterpret_cast<void (*)(void*, const Event&, void*)>(rawCallback),
            reinterpret_cast<void*>(memberFunction)
        );
    }

    template<class T>
    void unsubscribe(EventType type, T* instance, void (T::*memberFunction)(const Event&)) {
        auto& eventListeners = subscribers[type];
        eventListeners.erase(
            std::remove_if(eventListeners.begin(), eventListeners.end(),
                [instance, memberFunction](const Subscription& sub) {
                    return sub.instance == instance && 
                           sub.memberFunctionPtr == reinterpret_cast<void*>(memberFunction);
                }
            ),
            eventListeners.end()
        );
    }

    void publish(const Event& event) {
        for (const auto& sub : subscribers[event.type]) {
            sub.invoke(event);
        }
    }

private:
    std::unordered_map<EventType, std::vector<Subscription>> subscribers;
};
