#ifndef _BOUNDINGBOX
#define _BOUNDINGBOX

#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/geometry/BoxGeometry.hpp"

class CollisionAABB;
class Plane;
class Ray;
class ConvexHull;
struct ContactManifold;
class DynamicObject;
class ShaderProgram;
class OBBContactDetails;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

class OBB : public CollisionShape, public BoxGeometry {
    public:


        // Construction / update
        OBB();
        // Collision logic
        CollisionResult* collideWith(const CollisionShape* other) const override;
        CollisionResult* collideWithPlane(const Plane* plane) const override;
        CollisionResult* collideWithAABB(const CollisionAABB* aabb) const override;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override;
        CollisionResult* collideWithSphere(const Sphere* sphere) const {}
        CollisionResult* collideWithConvexHull(const ConvexHull* hull) const override {}
        CollisionResult* intersectRay(const Ray* other) const override;
        CollisionResult* collideWithOBB(const OBB* obb) const override {}
        // Contact manifold logic
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithAABB(const CollisionAABB* aabb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void printData(); 
        glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override;
        void render(const ShaderProgram* shader);

        OBBContactDetails* calculator;
        const ContactDetails& Calculator() const override;  
};

#endif