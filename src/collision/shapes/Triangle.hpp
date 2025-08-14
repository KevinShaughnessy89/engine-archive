#pragma once

#include <ostream>

#include "CollisionShape.hpp"
#include "collision/shapes/contact/TriangleContactDetails.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"
#include "core/PrecompiledHeader.hpp"

struct CollisionResult;
class ConvexHull;
class Plane;
class Ray;
class OBB;
class ContactManifold;
class ShaderProgram;

class Triangle : public CollisionShape {
   public:
    static int triangleIndex;
    glm::vec3 vertices[3];
    int indices[3];
    glm::vec3 normal;
    float planeOffset = 0.f;

    Triangle() {}
    Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC);
    Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
             int indexA, int indexB, int indexC);
    void defineBoundingVolume(GeometricData geoData) override;
    void update(Model* model) override;
    void render(const ShaderProgram* shader) override;

    CollisionResult* collideWith(const CollisionShape* other) const override;
    CollisionResult* collideWithPlane(const Plane* plane) const override;
    CollisionResult* collideWithAABB(const AABB* other) const override;
    CollisionResult* collideWithTriangle(const Triangle* triangle) const override;
    CollisionResult* intersectRay(const Ray* ray) const override;
    CollisionResult* intersectRayStraightDown(const Ray* ray) const;
    CollisionResult* collideWithOBB(const OBB* obb) const override;
    CollisionResult* collideWithSphere(const Sphere* sphere) const override;
    CollisionResult* collideWithConvexHull(const ConvexHull* hull) const override;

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

    void populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                           const CollisionResult* result,
                                           ContactResolver& contactResolver) const override;

    void populateContactManifoldWithTriangle(const Triangle& triangle, ContactManifold& manifold,
                                             const CollisionResult* result,
                                             ContactResolver& contactResolver) const override {}

    glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const override {}
    std::vector<int> getFurthestVertices(const glm::vec3& point) {}
    glm::vec3 getVertexAtIndex(int index) {}
    glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge, glm::vec3 normal) {}

    friend std::ostream& operator<<(std::ostream& os, const Triangle& t);
};