#pragma once
#include "core/PrecompiledHeader.hpp"

#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/contact/SphereContactDetails.hpp"
#include "collision/shapes/geometry/SphereGeometry.hpp"

class Plane;
class OBB;
class AABB;
class ConvexHull;
class Triangle;
class Ray;
class ContactManifold;

class Sphere : public CollisionShape {
   public:
    float radius;

    Sphere();
    Sphere(glm::vec3 center, float radius);
    void defineBoundingVolume(GeometricData geoData) override;
    void update(Model* model) override;
    void update(const glm::vec3& newPosition);
    void render(const ShaderProgram* shader) override;

    CollisionResult* collideWith(const CollisionShape* other) const override;
    CollisionResult* collideWithPlane(const Plane* plane) const override;
    CollisionResult* collideWithAABB(const AABB* other) const override;
    CollisionResult* collideWithTriangle(const Triangle* triangle) const override;
    CollisionResult* intersectRay(const Ray* ray) const override;
    CollisionResult* collideWithOBB(const OBB* obb) const override;
    CollisionResult* collideWithSphere(const Sphere* sphere) const override;
    CollisionResult* collideWithConvexHull(const ConvexHull* hull) const override;

    CollisionResult* sphereSweepAgainstTriangle(const Triangle* triangle) const;

    void populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                 const CollisionResult* result,
                                 ContactResolver& contactResolver) const override;
    void populateContactManifoldWithOBB(const OBB* obb, ContactManifold& manifold,
                                        const CollisionResult* result,
                                        ContactResolver& contactResolver) const {}
    void populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold,
                                         const CollisionResult* result,
                                         ContactResolver& contactResolver) const override;
    void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold,
                                          const CollisionResult* result,
                                          ContactResolver& contactResolver) const override;
    void populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                               ContactManifold& manifold,
                                               const CollisionResult* result,
                                               ContactResolver& contactResolver) const override;
    void populateContactManifoldWithTriangle(const Triangle& triangle, ContactManifold& manifold,
                                             const CollisionResult* result,
                                             ContactResolver& contactResolver) const override;

    void populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                           const CollisionResult* result,
                                           ContactResolver& contactResolver) const override;

    glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const override {return glm::vec3(0.0f);}
    std::vector<int> getFurthestVertices(const glm::vec3& point) {return std::vector<int>();}
    glm::vec3 getVertexAtIndex(int index) {return glm::vec3(0.0f);}
    glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge, glm::vec3 normal) {return glm::vec3(0.0f);}
};
