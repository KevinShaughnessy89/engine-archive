#include "core/PrecompiledHeader.hpp"
#include "Subscription.hpp"
#include "Event.hpp"

void Subscription::invoke(const Event& event) const {
    rawCallback_(instance, event, memberFunctionPtr);
}
