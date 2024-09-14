#include "ContactManifold.hpp"
#include "ContactResolver.hpp"
#include "physics/PhysicsObject.hpp"
#include "collision/CollisionObject.hpp"
#include "collision/shapes/CollisionShape.hpp"


bool ContactManifold::operator==(const ContactManifold& other) const {
    return bodyA->UID == other.bodyA->UID && bodyB->UID == other.bodyB->UID;
}

ContactManifold& ContactManifold::operator=(ContactManifold&& other) noexcept {
    if (this != &other) {
        // Move each member
        contacts = std::move(other.contacts);
        numContacts = other.numContacts;
        // maxContacts is const, so we don't move it
        bodyA = other.bodyA;
        bodyB = other.bodyB;

        // Reset the moved-from object
        other.contacts.clear();
        other.numContacts = 0;
        other.bodyA = nullptr;
        other.bodyB = nullptr;
    }
    return *this;
}

std::size_t ContactManifold::hash() const {
    std::size_t h1 = std::hash<std::string>{}(bodyA->UID);
    std::size_t h2 = std::hash<std::string>{}(bodyB->UID);
    return h1 ^ (h2 << 1);
}

ContactManifold::ContactManifold() {
    numContacts = 0;
    maxContacts = 4;
    bodyA = nullptr;
    bodyB = nullptr;
    contacts.resize(maxContacts);
}

bool ContactManifold::contactsStillValid(const ContactPoint& current) {
    for (const auto& contact : contacts) {
        if (*contact == current) return true;
    }
    return false;
}

void ContactManifold::update(const CollisionResult* result, ContactResolver contactResolver) {
    ContactManifold newManifold;

    if (bodyA != nullptr && bodyB != nullptr) {
      bodyA->getBoundingVolume()->populateContactManifold(bodyB->getBoundingVolume(), newManifold, result, contactResolver);
    }
    
    contacts.erase(std::remove_if(contacts.begin(), contacts.end(),
        [&newContacts = newManifold.contacts, &numContacts = this->numContacts](ContactPoint* oldContact) {
            auto it = std::find_if(newContacts.begin(), newContacts.end(),
                [&oldContact](const ContactPoint* newContact) {
                    return *oldContact == *newContact;
                });
            if (it != newContacts.end()) {
                // Update existing contact
                oldContact->position = (*it)->position;
                oldContact->normal = (*it)->normal;
                oldContact->penetrationDepth = (*it)->penetrationDepth;
                oldContact->numFrames++;
                // Mark this new contact as processed
                newContacts.erase(it);
                return false; // Keep this contact
            }
            numContacts--;
            return true; // Remove this contact
        }), contacts.end());

    // Add remaining new contacts
    for (const auto& newContact : newManifold.contacts) {
        if (numContacts < maxContacts) {
            contacts.push_back(newContact);
            numContacts++;
        }
    }
}