#pragma once

#include <ostream>

#include "collision/CollisionAliases.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/contact/TriangleContactDetails.hpp"
#include "collision/shapes/geometry/TriangleGeometry.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"

class ContactResolver;
class Model;
class ContactManifold;

class Triangle {
   public:
    // Geometry setup
    static void defineBoundingVolume(TriangleData& triangleData, const GeometricData& geoData);
    static void update(TriangleData& triangleData, const Model* model);

    // Collisions
    static CollisionResult collideWithPlane(const ShapeData& triangle, const ShapeData& plane);
    static CollisionResult collideWithAABB(const ShapeData& triangle, const ShapeData& aabb);
    static CollisionResult collideWithTriangle(const ShapeData& triangle, const ShapeData& other);
    static CollisionResult intersectRay(const ShapeData& triangle, const ShapeData& ray);
    static CollisionResult intersectRayStraightDown(const ShapeData& triangle,
                                                    const ShapeData& ray);
    static CollisionResult collideWithOBB(const ShapeData& triangle, const ShapeData& obb);
    static CollisionResult collideWithSphere(const ShapeData& triangle, const ShapeData& sphere);
    static CollisionResult collideWithConvexHull(const ShapeData& triangle, const ShapeData& hull);

    // Contact manifolds
    static void populateContactManifold(const ShapeData& triangle, const ShapeData& plane,
                                        ContactManifold& manifold, const CollisionResult& result,
                                        ContactResolver& contactResolver);

    static void populateContactManifoldWithOBB(const ShapeData& triangle, const ShapeData& obb,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(const ShapeData& triangle, const ShapeData& aabb,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(const ShapeData& triangle, const ShapeData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(const ShapeData& triangle,
                                                      const ShapeData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(const ShapeData& triangle,
                                                    const ShapeData& other,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(const ShapeData& triangle,
                                                  const ShapeData& sphere,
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