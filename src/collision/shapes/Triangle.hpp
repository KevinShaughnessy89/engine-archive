#pragma once

#include "collision/ContactResolver.hpp"
#include "core/PrecompiledHeader.hpp"
#include <ostream>

#include "collision/shapes/contact/TriangleContactDetails.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"
#include "collision/CollisionAliases.hpp"
#include "components/collision/ShapeData.hpp"

class ContactResolver;
class Model;
class ContactManifold;

class Triangle {
   public:
    // Geometry setup
    static void defineBoundingVolume(TriangleData& triangleData, const GeometricData& geoData);
    static void update(TriangleData& triangleData, Model* model);

    // Collisions
    static CollisionResult collideWithPlane(TriangleData& triangle, const PlaneData& plane);
    static CollisionResult collideWithAABB(TriangleData& triangle, const AABBData& aabb);
    static CollisionResult collideWithTriangle(TriangleData& triangle, const TriangleData& other);
    static CollisionResult intersectRay(TriangleData& triangle, const RayData& ray);
    static CollisionResult intersectRayStraightDown(TriangleData& triangle, const RayData& ray);
    static CollisionResult collideWithOBB(TriangleData& triangle, const OBBData& obb);
    static CollisionResult collideWithSphere(TriangleData& triangle, const SphereData& sphere);
    static CollisionResult collideWithConvexHull(TriangleData& triangle, const ConvexHullData& hull);

    // Contact manifolds
    static void populateContactManifold(TriangleData& triangle, const PlaneData& plane,
                                        ContactManifold& manifold,
                                        const CollisionResult& result,
                                        ContactResolver& contactResolver);

    static void populateContactManifoldWithOBB(TriangleData& triangle, const OBBData& obb,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(TriangleData& triangle, const AABBData& aabb,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(TriangleData& triangle, const PlaneData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(TriangleData& triangle,
                                                      const ConvexHullData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(TriangleData& triangle,
                                                    const TriangleData& other,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(TriangleData& triangle,
                                                  const SphereData& sphere,
                                                  ContactManifold& manifold,
                                                  const CollisionResult& result,
                                                  ContactResolver& contactResolver);

    // Helpers operating on data
    static glm::vec3 calculateContactNormal(const TriangleData& triangle,
                                            const glm::vec3& intersectionPoint);

    static std::vector<int> getFurthestVertices(const TriangleData& triangle,
                                                const glm::vec3& point);

    static glm::vec3 getVertexAtIndex(const TriangleData& triangle, int index);

    static glm::vec3 getOppositeEdgeCenter(const TriangleData& triangle,
                                           const std::pair<glm::vec3, glm::vec3>& edge,
                                           const glm::vec3& normal);

    friend std::ostream& operator<<(std::ostream& os, const TriangleData& triangle);
};