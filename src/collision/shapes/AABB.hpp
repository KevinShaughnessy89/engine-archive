#pragma once
#include "core/PrecompiledHeader.hpp"

#include "collision/shapes/contact/AABBContactDetails.hpp"
#include "collision/shapes/geometry/AABBGeometry.hpp"
#include "collision/CollisionAliases.hpp"
#include "components/collision/ShapeData.hpp"
#include "collision/CollisionResult.hpp"

class ContactManifold;
class ContactResolver;

class AABB {
   public:
    // Geometry setup
    static void defineBoundingVolume(AABBData& aabbData, const GeometricData& geoData);
    static void update(AABBData& aabbData, Model* model);

    // Collisions
    static CollisionResult collideWithPlane(AABBData& aabb, const PlaneData& plane);
    static CollisionResult collideWithAABB(AABBData& aabb, const AABBData& other);
    static CollisionResult collideWithTriangle(AABBData& aabb, const TriangleData& triangle);
    static CollisionResult intersectRay(AABBData& aabb, const RayData& ray);
    static CollisionResult collideWithOBB(AABBData& aabb, const OBBData& obb);
    static CollisionResult collideWithSphere(AABBData& aabb, const SphereData& sphere);
    static CollisionResult collideWithConvexHull(AABBData& aabb, const ConvexHullData& hull);

    // Contact manifolds
    static void populateContactManifold(AABBData& aabb, const PlaneData& plane,
                                        ContactManifold& manifold,
                                        const CollisionResult& result,
                                        ContactResolver& contactResolver);

    static void populateContactManifoldWithOBB(AABBData& aabb, const OBBData& obb,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(AABBData& aabb, const AABBData& other,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(AABBData& aabb, const PlaneData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(AABBData& aabb,
                                                      const ConvexHullData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(AABBData& aabb,
                                                    const TriangleData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(AABBData& aabb,
                                                  const SphereData& sphere,
                                                  ContactManifold& manifold,
                                                  const CollisionResult& result,
                                                  ContactResolver& contactResolver);

    // Helpers operating on data
    static glm::vec3 calculateContactNormal(const AABBData& aabb,
                                            const glm::vec3& intersectionPoint);

    static std::vector<int> getFurthestVertices(const AABBData& aabb,
                                                const glm::vec3& point);

    static glm::vec3 getVertexAtIndex(const AABBData& aabb, int index);

    static glm::vec3 getOppositeEdgeCenter(const AABBData& aabb,
                                           const std::pair<glm::vec3, glm::vec3>& edge,
                                           const glm::vec3& normal);
};