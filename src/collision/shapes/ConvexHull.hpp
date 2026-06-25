#include "core/PrecompiledHeader.hpp"
#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "collision/shapes/CollisionShape.hpp"
#include "collision/CollisionAliases.hpp"
#include "collision/CollisionResult.hpp"

class Plane;
class ConvexHullContactDetails;
class Triangle;

class ConvexHull : public CollisionShape {
   public:
    std::vector<int> indices;
    std::vector<glm::vec3> vertices;
    std::vector<Triangle*> initialFaces;
    std::vector<Triangle*> currentFaces;
    quickhull::ConvexHull<float> hull;
    std::vector<int> cornerIndices;
    std::vector<std::vector<int>> adjacencyList;
    ConvexHull();
    virtual ~ConvexHull() = default;

    void defineBoundingVolume(GeometricData geoData);
    void update(Model* model);

    CollisionResultPtr collideWith(const CollisionShape* other) const override;
    CollisionResultPtr collideWithPlane(const Plane* plane) const override;
    CollisionResultPtr collideWithAABB(const AABB* other) const override;
    CollisionResultPtr collideWithTriangle(const Triangle* triangle) const override;
    CollisionResultPtr intersectRay(const Ray* ray) const override;
    CollisionResultPtr collideWithOBB(const OBB* obb) const override;
    CollisionResultPtr collideWithSphere(const Sphere* sphere) const override;
    CollisionResultPtr collideWithConvexHull(const ConvexHull* hull) const override;

    void populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                 const CollisionResultPtr result,
                                 ContactResolver& contactResolver) const override;
    void populateContactManifoldWithOBB(const OBB* obb, ContactManifold& manifold,
                                        const CollisionResultPtr result,
                                        ContactResolver& contactResolver) const {}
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

    void populateContactManifoldWithTriangle(const Triangle& triangle, ContactManifold& manifold,
                                             const CollisionResultPtr result,
                                             ContactResolver& contactResolver) const override {}

    void populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                           const CollisionResultPtr result,
                                           ContactResolver& contactResolver) const override {}

    glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const override {return glm::vec3(0.0f);}
    std::vector<int> getFurthestVertices(const glm::vec3& point) {return std::vector<int>();}
    glm::vec3 getVertexAtIndex(int index) {return glm::vec3(0.0f);}
    glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge, glm::vec3 normal) {return glm::vec3(0.0f);}
};

#endif
