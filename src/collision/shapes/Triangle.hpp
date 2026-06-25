#pragma once

#include "core/PrecompiledHeader.hpp"
#include <ostream>

#include "CollisionShape.hpp"
#include "collision/shapes/contact/TriangleContactDetails.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"
#include "collision/CollisionAliases.hpp"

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

    void defineBoundingVolume(GeometricData geoData);
    void update(Model* model);

    Triangle() {}
    Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC);
    Triangle(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& vertexC,
             int indexA, int indexB, int indexC);

    CollisionResultPtr collideWith(const CollisionShape* other) const override;
    CollisionResultPtr collideWithPlane(const Plane* plane) const override;
    CollisionResultPtr collideWithAABB(const AABB* other) const override;
    CollisionResultPtr collideWithTriangle(const Triangle* triangle) const override;
    CollisionResultPtr intersectRay(const Ray* ray) const override;
    CollisionResultPtr intersectRayStraightDown(const Ray* ray) const;
    CollisionResultPtr collideWithOBB(const OBB* obb) const override;
    CollisionResultPtr collideWithSphere(const Sphere* sphere) const override;
    CollisionResultPtr collideWithConvexHull(const ConvexHull* hull) const override;

    void populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                 const CollisionResultPtr result,
                                 ContactResolver& contactResolver) const override;
    void populateContactManifoldWithOBB(const OBB* obb, ContactManifold& manifold,
                                        const CollisionResultPtr result,
                                        ContactResolver& contactResolver) const override {}
    void populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold,
                                         const CollisionResultPtr result,
                                         ContactResolver& contactResolver) const override;
    void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold,
                                          const CollisionResultPtr result,
                                          ContactResolver& contactResolver) const override;
    void populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                               ContactManifold& manifold,
                                               const CollisionResultPtr result,
                                               ContactResolver& contactResolver) const override;

    void populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                           const CollisionResultPtr result,
                                           ContactResolver& contactResolver) const override;

    void populateContactManifoldWithTriangle(const Triangle& triangle, ContactManifold& manifold,
                                             const CollisionResultPtr result,
                                             ContactResolver& contactResolver) const override {}

    glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const override {return glm::vec3(0.0f);}
    std::vector<int> getFurthestVertices(const glm::vec3& point) {return std::vector<int>();}
    glm::vec3 getVertexAtIndex(int index) {return glm::vec3(0.0f);}
    glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge, glm::vec3 normal) {return glm::vec3(0.0f);}

    friend std::ostream& operator<<(std::ostream& os, const Triangle& t);
};
