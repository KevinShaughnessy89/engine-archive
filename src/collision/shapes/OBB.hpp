#ifndef _BOUNDINGBOX
#define _BOUNDINGBOX

#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/CollisionShape.hpp"

class AABB;
class Plane;
class Ray;
class ConvexHull;
struct ContactManifold;
class DynamicObject;
class ShaderProgram;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

class OBB : public CollisionShape {
    public:
        std::vector<glm::vec3> initialCorners;
        std::vector<glm::vec3> currentCorners;
        std::array<glm::vec3, 3> initialAxes;
        std::array<glm::vec3, 3> currentAxes;
        glm::vec3 halfExtents;
        
        OBB();
        
        void defineBoundingVolume(Model* objectModel) override;
        void update(PhysicsObject* obj) override;
        void render(const ShaderProgram* shader) override;
        
        CollisionResult* collideWith(const CollisionShape* other) const override;
        CollisionResult* collideWithPlane(const Plane* plane) const override;
        CollisionResult* collideWithAABB(const AABB* other) const override;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override;
        CollisionResult* intersectRay(const Ray* ray) const override;
        CollisionResult* collideWithOBB(const OBB* obb) const override;
        CollisionResult* collideWithSphere(const Sphere* sphere) const override;
        CollisionResult* collideWithConvexHull(const ConvexHull* hull) const override;

        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithOBB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const {}
        void populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;

        glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const override {}
        std::vector<int> getFurthestVertices(const glm::vec3& point) {}
        glm::vec3 getVertexAtIndex(int index) {}
        glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge, glm::vec3 normal) {}
};

#endif