#ifndef _OBJECTCONTACT
#define _OBJECTCONTACT

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
class PhysicsObject;
class DynamicObject;
class StaticObject;
enum class FeatureID;

struct CollisionResult {
    bool collided = false;
    glm::vec3 intersectionPoint = glm::vec3(std::numeric_limits<float>::quiet_NaN());
    glm::vec3 normal = glm::vec3(0.0f, 0.0f, 0.0f);
    operator bool() const { return collided; }
};

struct ContactPoint {

    ContactPoint();
    glm::vec3 position;
    glm::vec3 normal;
    float penetrationDepth;
    float frictionCoefficient;
    FeatureID* id;
    int numFrames = 0;

    bool operator==(const ContactPoint& other) const;
    size_t hash() const;
};

class ContactManifold {
    public:
        ContactManifold();
        std::vector<ContactPoint*> contacts;
        int numContacts;
        const int maxContacts = 4;
        PhysicsObject* bodyA;
        PhysicsObject* bodyB;

        std::size_t hash() const;
        bool operator==(const ContactManifold& other) const;
        ContactManifold(ContactManifold&& other) noexcept = default;
        ContactManifold& operator=(ContactManifold&& other) noexcept;

        void update(const CollisionResult& result);
        bool contactsStillValid(const ContactPoint& contact);
};

namespace std {
    template<>
    struct hash<ContactManifold> {
        std::size_t operator()(const ContactManifold& cm) const {
            return cm.hash();
        }
    };
}

void addContactPoint(ContactManifold& manifold, const glm::vec3& position, const glm::vec3& normal, float penetrationDepth);
void resolveDDCollision(ContactManifold& manifold);
void resolveDSCollision( const ContactManifold& contact, float duration);
FeatureID* getAABBFeatureID(const glm::vec3& pointCoordinates);
calculateSingleContactMomentArm(manifold);
calculateTwoContactMomentArm(manifold);
calculateThreeContactMomentArm(manifold);
calculateMultiContactMomentArm(manifold);
#endif