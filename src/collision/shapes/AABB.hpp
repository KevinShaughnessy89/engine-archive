#pragma once
#include "collision/CollisionAliases.hpp"
#include "collision/CollisionResult.hpp"
#include "collision/shapes/contact/AABBContactDetails.hpp"
#include "collision/shapes/geometry/AABBGeometry.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"

class ContactManifold;
class ContactResolver;

class AABB {
   public:
    // Geometry setup
    static void defineBoundingVolume(AABBData& aabbData, const GeometricData& geoData);
    static void update(AABBData& aabbData, Model* model);

    // Collisions
    static CollisionResult collideWithPlane(ShapeData& aabb, const PlaneData& plane);
    static CollisionResult collideWithAABB(const ShapeData& aabb, const ShapeData& other);
    static CollisionResult collideWithTriangle(ShapeData& aabb, const TriangleData& triangle);
    static CollisionResult intersectRay(ShapeData& aabb, const RayData& ray);
    static CollisionResult collideWithOBB(ShapeData& aabb, const OBBData& obb);
    static CollisionResult collideWithSphere(ShapeData& aabb, const SphereData& sphere);
    static CollisionResult collideWithConvexHull(ShapeData& aabb, const ConvexHullData& hull);

    // Contact manifolds
    static void populateContactManifold(ShapeData& aabb, const PlaneData& plane,
                                        ContactManifold& manifold, const CollisionResult& result,
                                        ContactResolver& contactResolver);

    static void populateContactManifoldWithOBB(ShapeData& aabb, const OBBData& obb,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(ShapeData& aabb, const ShapeData& other,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(ShapeData& aabb, const PlaneData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(ShapeData& aabb,
                                                      const ConvexHullData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(ShapeData& aabb, const TriangleData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(ShapeData& aabb, const SphereData& sphere,
                                                  ContactManifold& manifold,
                                                  const CollisionResult& result,
                                                  ContactResolver& contactResolver);

    // Helpers operating on data
    static glm::vec3 calculateContactNormal(const AABBData& aabb,
                                            const glm::vec3& intersectionPoint);

    static std::vector<int> getFurthestVertices(const AABBData& aabb, const glm::vec3& point);

    static glm::vec3 getVertexAtIndex(const AABBData& aabb, int index);

    static glm::vec3 getOppositeEdgeCenter(const AABBData& aabb,
                                           const std::pair<glm::vec3, glm::vec3>& edge,
                                           const glm::vec3& normal);
};