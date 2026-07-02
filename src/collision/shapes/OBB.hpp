#pragma once
#include "collision/CollisionResult.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"

class ContactManifold;
class ContactResolver;
class Model;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

class OBB {
   public:
    // Geometry setup
    static void defineBoundingVolume(OBBData& obbData, const GeometricData& geoData);
    static void update(OBBData& obbData, Model* model);

    // Collisions
    static CollisionResult collideWithPlane(const OBBData& obb, const PlaneData& plane);
    static CollisionResult collideWithAABB(const OBBData& obb, const AABBData& aabb);
    static CollisionResult collideWithTriangle(const OBBData& obb, const TriangleData& triangle);
    static CollisionResult intersectRay(const OBBData& obb, const RayData& ray);
    static CollisionResult collideWithOBB(const OBBData& obb, const OBBData& other);

    // Contact manifolds
    static void populateContactManifoldWithOBB(const OBBData& obb, const OBBData& other,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver) {}

    static void populateContactManifoldWithPlane(const OBBData& obb, const PlaneData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(const ShapeData& obb,
                                                      const ShapeData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(const OBBData& obb,
                                                    const TriangleData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(const OBBData& obb, const SphereData& sphere,
                                                  ContactManifold& manifold,
                                                  const CollisionResult& result,
                                                  ContactResolver& contactResolver);

    // Helpers operating on data
    static glm::vec3 calculateContactNormal(const OBBData& obb, const glm::vec3& intersectionPoint);

    static std::vector<int> getFurthestVertices(const OBBData& obb, const glm::vec3& point);

    static glm::vec3 getVertexAtIndex(const OBBData& obb, int index);

    static glm::vec3 getOppositeEdgeCenter(const OBBData& obb,
                                           const std::pair<glm::vec3, glm::vec3>& edge,
                                           const glm::vec3& normal);
};