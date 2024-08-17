#ifndef _SHAPE
#define _SHAPE

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionEnums.h"

class Plane;
class OBB;
class PhysicsObject;
class Ray;
struct ContactManifold;
struct CollisionResult;
class ContactResolver;
class ShaderProgram;

namespace std {
    template<>
    struct hash<FeatureID> {
        size_t operator() (const FeatureID& id) const {
            return hash<underlying_type_t<FeatureID>>{}(static_cast<underlying_type_t<FeatureID>>(id));
        }
    };
}


class Shape {
    public:
        virtual ~Shape() = default;
        virtual void update(PhysicsObject* obj) = 0;
        virtual CollisionResult* collideWith(const Shape& other) const = 0;
        virtual CollisionResult* collideWithPlane(const Plane& sphere) const = 0;
        virtual CollisionResult* collideWithAABB(const OBB& obb) const = 0;
        virtual CollisionResult* intersectRay(const Ray& ray) const = 0;
        virtual void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const = 0;
        virtual glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const = 0;
        virtual FeatureID getFeatureID(const glm::vec3& pointCoordinates) const = 0;
        virtual std::vector<int> getFurthestVertices(const glm::vec3& positon) const = 0;
        virtual glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const = 0;
        virtual glm::vec3 getVertexAtIndex(const int index) const = 0;
        virtual int getVertexCount() const = 0;
        virtual void render(const ShaderProgram* shader, AssetType assetType) = 0;
        static glm::vec3 closestPointOnLine(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd);
        enum class Type {
            ConvexHull,
            OBB,
            Plane,
            Projectile
        };
        Type type;
};

 #endif