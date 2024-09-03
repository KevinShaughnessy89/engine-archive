#ifndef _BOUNDINGBOX
#define _BOUNDINGBOX

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionShape.h"

class Plane;
class Ray;
class ConvexHull;
struct ContactManifold;
class DynamicObject;
class ShaderProgram;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

class OBB : public CollisionShape, public BoxGeometry {
    public:


        // Construction / update
        OBB();
        // Collision logic
        CollisionResult* collideWith(const CollisionShape* other) const override;
        CollisionResult* collideWithPlane(const Plane* plane) const override;
        CollisionResult* collideWithAABB(const OBB* obb) const override;
        CollisionResult* collideWithTriangle(const Triangle* triangle) const override;
        CollisionResult* collideWithSphere(const Sphere* sphere) const {}
        CollisionResult* intersectRay(const Ray* other) const override;
        CollisionResult* collideWithOBB(const OBB* obb) const {}
        // Contact manifold logic
        void populateContactManifold(const CollisionShape* other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithAABB(const OBB* obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithConvexHull(const ConvexHull& convexHull, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override {}
        void printData();        
};

#endif