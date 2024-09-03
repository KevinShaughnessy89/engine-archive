#ifndef _SHAPE
#define _SHAPE

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionEnums.h"

class Plane;
class OBB;
class PhysicsObject;
class Ray;
class ConvexHull;
struct ContactManifold;
struct CollisionResult;
class ContactResolver;
class ShaderProgram;
class Triangle;

enum class CollisionType {
    ConvexHull,
    AABB,
    OBB,
    Sphere,
    TerrainTriangle
};

namespace std {
    template<>
    struct hash<FeatureID> {
        size_t operator() (const FeatureID& id) const {
            return hash<underlying_type_t<FeatureID>>{}(static_cast<underlying_type_t<FeatureID>>(id));
        }
    };
}

class CollisionShape {
    public:
        virtual ~CollisionShape() = default;
        virtual CollisionResult* collideWith(const CollisionShape* other) const = 0;
        virtual CollisionResult* collideWithPlane(const Plane* plane) const = 0;
        virtual CollisionResult* collideWithAABB(const OBB* obb) const = 0;
        virtual CollisionResult* collideWithTriangle(const Triangle* triangle) const = 0;
        virtual CollisionResult* intersectRay(const Ray* ray) const = 0;
        virtual CollisionResult* collideWithOBB(const OBB* obb) const = 0;
        virtual CollisionResult* collideWithSphere(const Sphere* sphere) const = 0;
        virtual CollisionResult* collideWithConvexHull(const ConvexHull* hull) const = 0;
        virtual void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void render(const ShaderProgram* shader, AssetType assetType) = 0;
        static VolumeType createType(const std::string& typeStr);
        static std::string toString(const VolumeType type);
        VolumeType type;
};

 #endif