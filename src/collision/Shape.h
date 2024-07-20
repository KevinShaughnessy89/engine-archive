#ifndef _SHAPE
#define _SHAPE

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class Plane;
class OBB;
class PhysicsObject;
class Ray;
struct ContactManifold;
struct CollisionResult;

enum class FeatureID {
    // Vertices (8)
    AABB_VERTEX_000, AABB_VERTEX_001, AABB_VERTEX_010, AABB_VERTEX_011,
    AABB_VERTEX_100, AABB_VERTEX_101, AABB_VERTEX_110, AABB_VERTEX_111,
    
    // Edges (12)
    AABB_EDGE_X00, AABB_EDGE_X_01, AABB_EDGE_X_10, AABB_EDGE_X_11,
    AABB_EDGE_Y_00, AABB_EDGE_Y_01, AABB_EDGE_Y_10, AABB_EDGE_Y_11,
    AABB_EDGE_Z_00, AABB_EDGE_Z_01, AABB_EDGE_Z_10, AABB_EDGE_Z_11,
    
    // Faces (6)
    AABB_FACE_X_NEG, AABB_FACE_X_POS,
    AABB_FACE_Y_NEG, AABB_FACE_Y_POS,
    AABB_FACE_Z_NEG, AABB_FACE_Z_POS,
    DEFAULT
};
class Shape {
    public:
        virtual ~Shape() = default;
        virtual void update(PhysicsObject& obj) = 0;
        virtual CollisionResult collideWith(const Shape& other) const = 0;
        virtual CollisionResult collideWithPlane(const Plane& sphere) const = 0;
        virtual CollisionResult collideWithAABB(const OBB& obb) const = 0;
        virtual CollisionResult intersectRay(const Ray& ray) const = 0;
        virtual void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const = 0;
        virtual void populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult& result) const = 0;
        virtual void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const = 0;
        virtual glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const = 0;
        virtual FeatureID getFeatureID(const glm::vec3& pointCoordinates) const = 0;
        virtual std::vector<int> getFurthestVertices(const glm::vec3& positon) const = 0;
        virtual glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB) const = 0;
        virtual glm::vec3 getVertexAtIndex(const int index) const = 0;
        virtual int getVertexCount() const = 0;
        enum class Type {
            OBB,
            Plane,
            Projectile
        };
        Type type;
};

 #endif