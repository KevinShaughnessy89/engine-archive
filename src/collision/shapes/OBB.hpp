#pragma once
#include "core/PrecompiledHeader.hpp"

#include "collision/CollisionAliases.hpp"
#include "components/collision/ShapeData.hpp"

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
    static CollisionResult collideWithPlane(OBBData& obb, const PlaneData& plane);
    static CollisionResult collideWithAABB(OBBData& obb, const AABBData& aabb);
    static CollisionResult collideWithTriangle(OBBData& obb, const TriangleData& triangle);
    static CollisionResult intersectRay(OBBData& obb, const RayData& ray);
    static CollisionResult collideWithOBB(OBBData& obb, const OBBData& other);
    static CollisionResult collideWithSphere(OBBData& obb, const SphereData& sphere);
    static CollisionResult collideWithConvexHull(OBBData& obb, const ConvexHullData& hull);

    // Contact manifolds
    static void populateContactManifold(OBBData& obb, const PlaneData& plane,
                                        ContactManifold& manifold,
                                        const CollisionResult& result,
                                        ContactResolver& contactResolver);

    static void populateContactManifoldWithOBB(OBBData& obb, const OBBData& other,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(OBBData& obb, const AABBData& aabb,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(OBBData& obb, const PlaneData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(OBBData& obb,
                                                      const ConvexHullData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(OBBData& obb,
                                                    const TriangleData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(OBBData& obb,
                                                  const SphereData& sphere,
                                                  ContactManifold& manifold,
                                                  const CollisionResult& result,
                                                  ContactResolver& contactResolver);

    // Helpers operating on data
    static glm::vec3 calculateContactNormal(const OBBData& obb,
                                            const glm::vec3& intersectionPoint);

    static std::vector<int> getFurthestVertices(const OBBData& obb,
                                                const glm::vec3& point);

    static glm::vec3 getVertexAtIndex(const OBBData& obb, int index);

    static glm::vec3 getOppositeEdgeCenter(const OBBData& obb,
                                           const std::pair<glm::vec3, glm::vec3>& edge,
                                           const glm::vec3& normal);
};