#pragma once
#include "core/PrecompiledHeader.hpp"

class PhysicsObject;
class DynamicObject;
struct CollisionResult;
class ContactResolver;
struct ContactPoint;
class TerrainTriangle;

class ContactManifold {
   public:
    ContactManifold();
    std::vector<ContactPoint*> contacts;
    int numContacts = 0;
    int maxContacts = 4;
    PhysicsObject* bodyA = nullptr;
    PhysicsObject* bodyB = nullptr;
    TerrainTriangle* terrainTriangle = nullptr;

    std::size_t hash() const;
    bool operator==(const ContactManifold& other) const;
    ContactManifold(PhysicsObject* bodyA, PhysicsObject* bodyB) : bodyA(bodyA), bodyB(bodyB) {}
    // ADDITIONAL: Add this method to your collision detection system
    ContactManifold(PhysicsObject* bodyA, TerrainTriangle* terrainTriangle)
        : bodyA(bodyA), terrainTriangle(terrainTriangle) {}
    ContactManifold(ContactManifold&& other) noexcept = default;
    ContactManifold& operator=(ContactManifold&& other) noexcept;

    void update(const CollisionResult* result, ContactResolver contactResolver);
    bool contactsStillValid(const ContactPoint& contact);
    bool isSeperated = false;
};

namespace std {
template <>
struct hash<ContactManifold> {
    std::size_t operator()(const ContactManifold& cm) const { return cm.hash(); }
};
}  // namespace std
