#pragma once

#include "core/PrecompiledHeader.hpp"
#include "components/collision/ShapeData.hpp"
#include "collision/CollisionResult.hpp"

class ContactManifold;

class Sphere {
public:
    Sphere();
    Sphere(glm::vec3 center, float radius);

    // Geometry setup
    static void defineBoundingVolume(SphereData& sphereData, const GeometricData& geoData);
    static void update(SphereData& sphereData, Model* model);

    // Collisions
    static CollisionResult collideWithPlane(SphereData& sphere, const PlaneData& plane);
    static CollisionResult collideWithAABB(SphereData& sphere, const AABBData& aabb);
    static CollisionResult collideWithTriangle(SphereData& sphere, const TriangleData& triangle);
    static CollisionResult intersectRay(SphereData& sphere, const RayData& ray);
    static CollisionResult collideWithOBB(SphereData& sphere, const OBBData& obb);
    static CollisionResult collideWithSphere(SphereData& sphere, const SphereData& other);
    static CollisionResult collideWithConvexHull(SphereData& sphere, const ConvexHullData& hull);

    static CollisionResult sphereSweepAgainstTriangle(SphereData& sphere, const TriangleData& triangle);

    // Contact manifolds
    static void populateContactManifold(SphereData& sphere, const PlaneData& plane,
                                        ContactManifold& manifold,
                                        const CollisionResult& result,
                                        ContactResolver& contactResolver);

    static void populateContactManifoldWithOBB(SphereData& sphere, const OBBData& obb,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(SphereData& sphere, const AABBData& aabb,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(SphereData& sphere, const PlaneData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(SphereData& sphere,
                                                      const ConvexHullData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(SphereData& sphere,
                                                    const TriangleData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(SphereData& sphere,
                                                  const SphereData& other,
                                                  ContactManifold& manifold,
                                                  const CollisionResult& result,
                                                  ContactResolver& contactResolver);

    // Helpers operating on data
    static glm::vec3 calculateContactNormal(const SphereData& sphere,
                                            const glm::vec3& intersectionPoint);

    static std::vector<int> getFurthestVertices(const SphereData& sphere,
                                                 const glm::vec3& point);

    static glm::vec3 getVertexAtIndex(const SphereData& sphere, int index);

    static glm::vec3 getOppositeEdgeCenter(const SphereData& sphere,
                                           const std::pair<glm::vec3, glm::vec3>& edge,
                                           const glm::vec3& normal);
};