#ifndef _COLLISIONMANAGER
#define _COLLISIONMANAGER

class PhysicsManager;
class ProjectileManager;
class CameraManager;
class EnvironmentManager;
class ContactResolver;
struct ContactPoint;
class PhysicsObject;
class Terrain;

#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"

struct PairHash {
    template<class T1, class T2>
    std::size_t operator() (const std::pair<T1,T2>& pair) const {
        auto h1 = std::hash<T1>{}(pair.first);
        auto h2 = std::hash<T2>{}(pair.second);
        return h1 ^ (h2 << 1);
    }
};

class ContactManifold {
    public:
        ContactManifold();
        std::vector<ContactPoint*> contacts;
        int numContacts = 0;
        int maxContacts = 4;
        PhysicsObject* bodyA;
        PhysicsObject* bodyB;

        std::size_t hash() const;
        bool operator==(const ContactManifold& other) const;
        ContactManifold(ContactManifold&& other) noexcept = default;
        ContactManifold& operator=(ContactManifold&& other) noexcept;

        void update(const CollisionResult* result, ContactResolver contactResolver);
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

class CollisionManager {

    public:
        CollisionManager() {}
        void ProcessCollisions(float duration);
        void checkProjectileCollisions();
        void checkDynamicObjectCollisions(float duration);
        void checkDynamicStaticObjectCollisions(float duration);
        void checkCameraCollisions();
        void checkObjectTerrainCollisions();
        void checkCameraTerrainCollisions();
    private:
        std::unordered_map<std::pair<std::string,std::string>, ContactManifold, PairHash> contactManifolds;
};

#endif