#pragma once

#include "core/PrecompiledHeader.hpp"
#include "CollisionResult.hpp"
#include "ContactPoint.hpp"
class PhysicsObject;
class DynamicObject;
class StaticObject;
class CollisionShape;
class ContactManifold;

class ContactResolver {
   public:
    ContactResolver();
    std::vector<float> gompertzNodes;
    std::vector<glm::vec3> rendering;
    float averageTime;
    float referenceAverageTime;
    float cumulativeDrift;
    std::vector<float> populateGompertzLookUp();
    void updateAverageTime(float duration);
    float calculateContactWeight(ContactPoint* contact, float duration);
    void addContactPoint(ContactManifold& manifold, const glm::vec3& position,
                         const glm::vec3& normal, float penetrationDepth,
                         const CollisionShape* boundingVolumeA,
                         const CollisionShape* boundingVolumeB);
    void resolveCollisionImpulse(const ContactManifold& manifold, DynamicObject* obj1, DynamicObject* obj2,
                          const float duration);
    void resolveCollisionImpulse(const ContactManifold& manifold, DynamicObject* dynamObj, float duration);
    void resolveCollisionImpulse(const ContactManifold&, float duration);
    void resolveCollisionConstraint(const ContactManifold& manifold);
    // FeatureID* getAABBFeatureID(const glm::vec3& pointCoordinates);
    glm::vec3 calculateMomentArm(const ContactManifold& manifold, DynamicObject* object);
    glm::vec3 calculateSingleContactMomentArm(const ContactManifold& manifold,
                                              DynamicObject* object);
    glm::vec3 calculateTwoContactMomentArm(const ContactManifold& manifold, DynamicObject* object);
    glm::vec3 calculateThreeContactMomentArm(const ContactManifold& manifold,
                                             DynamicObject* object);
    glm::vec3 calculateMultiContactMomentArm(const ContactManifold& manifold,
                                             DynamicObject* object);
    bool isCornerInContact(const glm::vec3& corner, const ContactManifold& manifold);
    glm::vec3 findNearestContactPoint(const glm::vec3& point, const ContactManifold& manifold);
};