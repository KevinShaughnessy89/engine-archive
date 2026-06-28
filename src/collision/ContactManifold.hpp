#pragma once
#include "ContactPoint.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"

class ContactManifold {
   public:
    std::vector<ContactPoint> contacts;
    int numContacts = 0;
    int maxContacts = 4;
    entt::entity a;
    entt::entity b;

    ContactManifold() = default;
    ContactManifold(entt::entity a, entt::entity b) : a(a), b(b) {}

    bool isSeperated = false;
};