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
    static CollisionResult collideWithPlane(const ShapeData& obb, const ShapeData& plane);
    static CollisionResult collideWithAABB(const ShapeData& obb, const ShapeData& aabb);
    static CollisionResult collideWithTriangle(const ShapeData& obb, const ShapeData& triangle);
    static CollisionResult intersectRay(const ShapeData& obb, const ShapeData& ray);
    static CollisionResult collideWithOBB(const ShapeData& obb, const ShapeData& other);
    static CollisionResult collideWithSphere(const ShapeData& obb, const ShapeData& sphere);
    static CollisionResult collideWithConvexHull(const ShapeData& obb, const ShapeData& hull);

    // Contact manifolds
    static void populateContactManifold(const ShapeData& obb, const ShapeData& plane,
                                        ContactManifold& manifold, const CollisionResult& result,
                                        ContactResolver& contactResolver);

    static void populateContactManifoldWithOBB(const ShapeData& obb, const ShapeData& other,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver);

    static void populateContactManifoldWithAABB(const ShapeData& obb, const ShapeData& aabb,
                                                ContactManifold& manifold,
                                                const CollisionResult& result,
                                                ContactResolver& contactResolver);

    static void populateContactManifoldWithPlane(const ShapeData& obb, const ShapeData& plane,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver);

    static void populateContactManifoldWithConvexHull(const ShapeData& obb,
                                                      const ShapeData& convexHull,
                                                      ContactManifold& manifold,
                                                      const CollisionResult& result,
                                                      ContactResolver& contactResolver);

    static void populateContactManifoldWithTriangle(const ShapeData& obb, const ShapeData& triangle,
                                                    ContactManifold& manifold,
                                                    const CollisionResult& result,
                                                    ContactResolver& contactResolver);

    static void populateContactManifoldWithSphere(const ShapeData& obb, const ShapeData& sphere,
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