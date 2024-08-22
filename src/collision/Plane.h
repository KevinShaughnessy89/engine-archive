#ifndef _PLANE
#define _PLANE

#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class OBB;
class Ray;
struct ContactManifold;
class ConvexHull;
class ShaderProgram;

class Plane : public Shape {
    public:
        glm::vec3 normal;
        float offset;
        glm::vec3 pointOnPlane;
        glm::vec3 min;
        glm::vec3 max;
        
        Plane();
        Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC);
        void update(PhysicsObject* obj) override {} // planes don't move right now.
        CollisionResult* collideWith(const Shape* other) const override;
        CollisionResult* collideWithPlane(const Plane* other) const override;
        CollisionResult* collideWithAABB(const OBB* obb) const override;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override {}
        CollisionResult* intersectRay(const Ray* ray) const override;
        void populateContactManifold(const Shape* other, ContactManifold& manifold, const CollisionResult* resul, ContactResolver& contactResolvert) const override;
        void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        glm::vec3 getPlanePlaneIntersectionPoint(const Plane* other) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override;
        bool isPointOnPlane(const glm::vec3& point);
        float getPenetrationDepth(const glm::vec3& point, const Plane* other) const;
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        std::vector<int> getFurthestVertices(const glm::vec3& point) const override {}
        void render(const ShaderProgram* shader, AssetType assetType) override;
        glm::vec3 getVertexAtIndex(const int index) const override {}
        int getVertexCount() const override {}
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
        glm::vec3 getMin() override { return min; }
        glm::vec3 getMax() override { return max; }
};      



#endif