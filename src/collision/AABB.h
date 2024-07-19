#ifndef _BOUNDINGBOX
#define _BOUNDINGBOX

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class Plane;
class Ray;
class Shape;
struct ContactManifold;
class DynamicObject;

class AABB : public Shape {
    public:
        std::vector<glm::vec3> initialCorners;
        std::vector<glm::vec3> currentCorners;
        glm::vec3 initialCenter;
        glm::vec3 currentCenter;
        static const std::vector<std::pair<int, int>> edgeIndices;
        std::vector<glm::vec3> getEdges() const;
        float r[3];
        float min[3];
        float max[3];
        AABB();
        AABB(PhysicsObject& obj);
        void update(PhysicsObject& obj) override;
        CollisionResult collideWith(const Shape& other) const override;
        CollisionResult collideWithPlane(const Plane& plane) const override;
        CollisionResult collideWithAABB(const AABB& other) const override;
        CollisionResult intersectRay(const Ray& other) const override;
        void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const override;
        void populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold, const CollisionResult& result) const override;
        void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const override;
        void printData();
        void projectAABBOntoAxis(const glm::vec3& axis, float& max, float& min) const;
        bool containsPoint(const glm::vec3& point) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override;


};

#endif