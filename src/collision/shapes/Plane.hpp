#ifndef _PLANE
#define _PLANE

#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/contact/AABBContactDetails.hpp"
#include "collision/shapes/geometry/PlaneGeometry.hpp"

class OBB;
class Ray;
struct ContactManifold;
class ConvexHull;
class ShaderProgram;

class Plane : public CollisionShape {
   public:
    glm::vec3 normal;
    float offset;
    glm::vec3 pointOnPlane;

    Plane() = default;
    Plane(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC);
    void defineBoundingVolume(GeometricData geoData) override;
    void update(Model* model) override;
    void render(const ShaderProgram* shader) override;

    CollisionResult* collideWith(const CollisionShape* other) const override;
    CollisionResult* collideWithPlane(const Plane* plane) const override;
    CollisionResult* collideWithAABB(const AABB* other) const override;
    CollisionResult* collideWithTriangle(const Triangle* triangle) const override;
    CollisionResult* intersectRay(const Ray* ray) const override;
    CollisionResult* collideWithOBB(const OBB* obb) const override;
    CollisionResult* collideWithSphere(const Sphere* sphere) const override;
    CollisionResult* collideWithConvexHull(const ConvexHull* hull) const override;

    void populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                 const CollisionResult* result,
                                 ContactResolver& contactResolver) const override;
    void populateContactManifoldWithOBB(const OBB* obb, ContactManifold& manifold,
                                        const CollisionResult* result,
                                        ContactResolver& contactResolver) const;
    void populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold,
                                         const CollisionResult* result,
                                         ContactResolver& contactResolver) const override {}
    void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold,
                                          const CollisionResult* result,
                                          ContactResolver& contactResolver) const override;
    void populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                               ContactManifold& manifold,
                                               const CollisionResult* result,
                                               ContactResolver& contactResolver) const override;
    void populateContactManifoldWithTriangle(const Triangle& triangle, ContactManifold& manifold,
                                             const CollisionResult* result,
                                             ContactResolver& contactResolver) const override {}

    void populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                           const CollisionResult* result,
                                           ContactResolver& contactResolver) const override {}

    glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const override {}
    std::vector<int> getFurthestVertices(const glm::vec3& point) {}
    glm::vec3 getVertexAtIndex(int index) {}
    glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge, glm::vec3 normal) {}
};

#endif