#include "collision/shapes/AABB.hpp"

#include "collision/ContactResolver.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/Model.hpp"

void AABB::defineBoundingVolume(AABBData& aabb, const GeometricData& geoData) {
    aabb.max = geoData.max;
    aabb.min = geoData.min;

    float rangeX = aabb.max.x - aabb.min.x;
    float rangeY = aabb.max.y - aabb.min.y;
    float rangeZ = aabb.max.z - aabb.min.z;

    glm::vec3 initialCenter =
        glm::vec3((aabb.max.x + aabb.min.x) / 2.0f, (aabb.max.y + aabb.min.y) / 2.0f,
                  (aabb.max.z + aabb.min.z) / 2.0f);

    aabb.halfExtents = glm::vec3(rangeX / 2.0f, rangeY / 2.0f, rangeZ / 2.0f);

    aabb.currentCenter = initialCenter;
    aabb.initialCenter = initialCenter;
}

void AABB::update(AABBData& aabb, Model* model) {
    aabb.currentCenter = glm::vec3(model->modelMatrix * glm::vec4(aabb.initialCenter, 1.0f));

    aabb.min = aabb.currentCenter - aabb.halfExtents;
    aabb.max = aabb.currentCenter + aabb.halfExtents;
}

CollisionResult AABB::collideWithPlane(ShapeData& aabb, const PlaneData& plane) {
    return CollisionResult();
}

CollisionResult AABB::collideWithAABB(const ShapeData& aabb, const ShapeData& other) {
    const AABBData& aabbData = std::get<AABBData>(aabb.data);
    const AABBData& otherData = std::get<AABBData>(other.data);

    CollisionResult result;

    glm::vec3 distance = glm::abs(aabbData.currentCenter - otherData.currentCenter);
    glm::vec3 sumHalfExtents = aabbData.halfExtents + otherData.halfExtents;

    if (glm::all(glm::lessThanEqual(distance, sumHalfExtents))) {
        result.collided = true;
    }

    return result;
}

CollisionResult AABB::collideWithTriangle(ShapeData& aabb, const TriangleData& triangle) {
    return CollisionResult();
}

CollisionResult AABB::intersectRay(ShapeData& aabb, const RayData& ray) {
    return CollisionResult();
}

CollisionResult AABB::collideWithOBB(ShapeData& aabb, const OBBData& obb) {
    return CollisionResult();
}

CollisionResult AABB::collideWithSphere(ShapeData& aabb, const SphereData& sphere) {
    return CollisionResult();
}

CollisionResult AABB::collideWithConvexHull(ShapeData& aabb, const ConvexHullData& hull) {
    return CollisionResult();
}

void AABB::populateContactManifold(ShapeData& aabb, const PlaneData& plane,
                                   ContactManifold& manifold, const CollisionResult& result,
                                   ContactResolver& contactResolver) {
    // Implementation
}

void AABB::populateContactManifoldWithOBB(ShapeData& aabb, const OBBData& obb,
                                          ContactManifold& manifold, const CollisionResult& result,
                                          ContactResolver& contactResolver) {
    // Implementation
}

void AABB::populateContactManifoldWithAABB(ShapeData& aabb, const ShapeData& other,
                                           ContactManifold& manifold, const CollisionResult& result,
                                           ContactResolver& contactResolver) {
    // Implementation
}

void AABB::populateContactManifoldWithPlane(ShapeData& aabb, const PlaneData& plane,
                                            ContactManifold& manifold,
                                            const CollisionResult& result,
                                            ContactResolver& contactResolver) {
    // Implementation
}

void AABB::populateContactManifoldWithConvexHull(ShapeData& aabb, const ConvexHullData& convexHull,
                                                 ContactManifold& manifold,
                                                 const CollisionResult& result,
                                                 ContactResolver& contactResolver) {
    // Implementation
}

void AABB::populateContactManifoldWithTriangle(ShapeData& aabb, const TriangleData& triangle,
                                               ContactManifold& manifold,
                                               const CollisionResult& result,
                                               ContactResolver& contactResolver) {
    // Implementation
}

void AABB::populateContactManifoldWithSphere(ShapeData& aabb, const SphereData& sphere,
                                             ContactManifold& manifold,
                                             const CollisionResult& result,
                                             ContactResolver& contactResolver) {
    // Implementation
}

glm::vec3 AABB::calculateContactNormal(const AABBData& aabb, const glm::vec3& intersectionPoint) {
    return glm::vec3(0.0f);
}

std::vector<int> AABB::getFurthestVertices(const AABBData& aabb, const glm::vec3& point) {
    return std::vector<int>();
}

glm::vec3 AABB::getVertexAtIndex(const AABBData& aabb, int index) {
    return glm::vec3(0.0f);
}

glm::vec3 AABB::getOppositeEdgeCenter(const AABBData& aabb,
                                      const std::pair<glm::vec3, glm::vec3>& edge,
                                      const glm::vec3& normal) {
    return glm::vec3(0.0f);
}