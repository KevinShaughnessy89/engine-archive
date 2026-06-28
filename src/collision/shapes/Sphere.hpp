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
    static CollisionResult collideWithPlane(const ShapeData& sphere, const ShapeData& plane);
    static CollisionResult collideWithAABB(const ShapeData& sphere, const ShapeData& aabb);
    static CollisionResult collideWithTriangle(const ShapeData& sphere, const ShapeData& triangle);
    static CollisionResult intersectRay(const ShapeData& sphere, const ShapeData& ray);
    static CollisionResult collideWithOBB(const ShapeData& sphere, const ShapeData& obb);
    static CollisionResult collideWithSphere(const ShapeData& sphere, const ShapeData& other);
    static CollisionResult collideWithConvexHull(const ShapeData& sphere, const ShapeData& hull);

    static CollisionResult sphereSweepAgainstTriangle(const ShapeData& sphere,
                                                      const ShapeData& triangle);

    static void populateContactManifoldWithOBB(const ShapeData& sphere, const ShapeData& obb,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(const ShapeData& sphere, const ShapeData& aabb,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(const ShapeData& sphere, const ShapeData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(const ShapeData& sphere,
                                                      const ShapeData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(const ShapeData& sphere,
                                                    const ShapeData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(const ShapeData& sphere, const ShapeData& other,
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