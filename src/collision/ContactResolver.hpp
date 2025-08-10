#ifndef _OBJECTCONTACT
#define _OBJECTCONTACT

#include "core/PrecompiledHeader.hpp"

class PhysicsObject;
class DynamicObject;
class StaticObject;
class CollisionShape;
class ContactManifold;

struct CollisionResult {
    bool collided = false;
    glm::vec3 intersectionPoint = glm::vec3(std::numeric_limits<float>::quiet_NaN());
    glm::vec3 normal = glm::vec3(0.0f, 0.0f, 0.0f);
    operator bool() const { return collided; }
    float penetrationDepth = 0.0f;
    float t = 0.f;

    CollisionResult() = default;
    CollisionResult(bool collided, const glm::vec3& intersectionPoint, const glm::vec3& normal,
                    float penetrationDepth)
        : collided(collided),
          intersectionPoint(intersectionPoint),
          normal(normal),
          penetrationDepth(penetrationDepth) {}
    CollisionResult(CollisionResult& other)
        : collided(other.collided),
          intersectionPoint(other.intersectionPoint),
          normal(other.normal),
          penetrationDepth(other.penetrationDepth) {}
};

struct ContactPoint {
    ContactPoint();
    ContactPoint(glm::vec3 position, glm::vec3 normal, float penetrationDepth)
        : position(position), normal(normal), penetrationDepth(penetrationDepth) {}
    glm::vec3 position;
    glm::vec3 normal;
    float penetrationDepth;
    float frictionCoefficient;
    // FeatureID idBodyA;
    // FeatureID idBodyB;
    int numFrames = 0;

    bool operator==(const ContactPoint& other) const;
    size_t hash() const;
};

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
    void resolveCollision(const ContactManifold& manifold, DynamicObject* obj1, DynamicObject* obj2,
                          const float duration);
    void resolveCollision(const ContactManifold& manifold, DynamicObject* dynamObj,
                          const TerrainTriangle* staticObject, float duration);
    void resolveCollision(const ContactManifold& manifold, const TerrainTriangle* staticObject,
                          DynamicObject* dynamObj, float duration);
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
#endif