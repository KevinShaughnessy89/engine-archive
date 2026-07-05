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

    void addContactPoint(const glm::vec3& position, const glm::vec3& normal,
                         float penetrationDepth) {
        if (numContacts < maxContacts) {
            ContactPoint contact;
            contact.position = position;
            contact.normal = normal;
            contact.penetrationDepth = penetrationDepth;
            contacts.push_back(contact);
            numContacts++;
        }
    }

    bool isSeperated = false;
};