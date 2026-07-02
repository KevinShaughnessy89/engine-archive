#pragma once

#include "collision/CollisionResult.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/PrecompiledHeader.hpp"

class Model;
class ContactResolver;
class ContactManifold;

class Sphere {
   public:
    Sphere() = default;

    // Geometry setup
    static void defineBoundingVolume(SphereData& sphereData, const GeometricData& geoData);
    static void update(SphereData& sphereData, const Model* model);

    // Collisions
    static CollisionResult collideWithAABB(const SphereData& sphere, const AABBData& aabb);
    static CollisionResult collideWithTriangle(const SphereData& sphere,
                                               const TriangleData& triangle);
    static CollisionResult collideWithOBB(const SphereData& sphere, const OBBData& obb);
    static CollisionResult collideWithSphere(const SphereData& sphere, const SphereData& other);
    static CollisionResult collideWithConvexHull(const ShapeData& sphere, const ShapeData& hull);

    static CollisionResult sphereSweepAgainstTriangle(const SphereData& sphere,
                                                      const TriangleData& triangle);

    static void populateContactManifoldWithOBB(const SphereData& sphere, const OBBData& obb,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(const SphereData& sphere, const PlaneData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(const SphereData& sphere,
                                                    const TriangleData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(const SphereData& sphere, const SphereData& other,
                                                  ContactManifold& manifold,
                                                  const CollisionResult& result,
                                                  ContactResolver& contactResolver);

    // Helpers operating on data
    static glm::vec3 calculateContactNormal(const SphereData& sphere,
                                            const glm::vec3& intersectionPoint) {
        return glm::vec3(0.f);
    }

    static std::vector<int> getFurthestVertices(const SphereData& sphere, const glm::vec3& point);

    static glm::vec3 getVertexAtIndex(const SphereData& sphere, int index);

    static glm::vec3 getOppositeEdgeCenter(const SphereData& sphere,
                                           const std::pair<glm::vec3, glm::vec3>& edge,
                                           const glm::vec3& normal);
};