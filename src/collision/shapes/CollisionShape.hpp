#pragma once
#include "core/PrecompiledHeader.hpp"

#include "collision/shapes/GeometricData.hpp"
#include "collision/shapes/geometry/ContactGeometry.hpp"
#include "collision/CollisionAliases.hpp"
#include "collision/CollisionType.hpp"

class Plane;
class OBB;
class AABB;
class StaticObject;
class DynamicObject;
class Sphere;
class Ray;
class ConvexHull;
class ContactManifold;
struct CollisionResult;
class ContactResolver;
class ShaderProgram;
class Triangle;
class Model;

class CollisionShape : public ContactGeometry {
   public:
    glm::vec3 initialCenter;
    glm::vec3 currentCenter;
    glm::vec3 previousCenter;
    glm::vec3 min;
    glm::vec3 max;

    virtual void defineBoundingVolume(GeometricData geoData) = 0;
    virtual void update(Model* model) = 0;

    CollisionShape() = default;

    CollisionShape(glm::vec3 initialCenter)
        : initialCenter(initialCenter),
        currentCenter(initialCenter),
        min(glm::vec3(0.0f)),
        max(glm::vec3(0.0f)) {
    }

    virtual CollisionResultPtr collideWith(const CollisionShape* other) const = 0;
    virtual CollisionResultPtr collideWithPlane(const PlaneData& plane) const = 0;
    virtual CollisionResultPtr collideWithAABB(const AABBData& other) const = 0;
    virtual CollisionResultPtr collideWithTriangle(const Triangle* triangle) const = 0;
    virtual CollisionResultPtr intersectRay(const Ray* ray) const = 0;
    virtual CollisionResultPtr collideWithOBB(const OBBData& obb) const = 0;
    virtual CollisionResultPtr collideWithSphere(const Sphere* sphere) const = 0;
    virtual CollisionResultPtr collideWithConvexHull(const ConvexHull* hull) const = 0;

    virtual void populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                         const CollisionResultPtr result,
                                         ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithOBB(const OBBData& obb, ContactManifold& manifold,
                                                const CollisionResultPtr result,
                                                ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithAABB(const AABBData& aabb, ContactManifold& manifold,
                                                 const CollisionResultPtr result,
                                                 ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithPlane(const PlaneData& plane, ContactManifold& manifold,
                                                  const CollisionResultPtr result,
                                                  ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                                       ContactManifold& manifold,
                                                       const CollisionResultPtr result,
                                                       ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithTriangle(const Triangle& triangle,
                                                     ContactManifold& manifold,
                                                     const CollisionResultPtr result,
                                                     ContactResolver& contactResolver) const = 0;

    virtual void populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                                   const CollisionResultPtr result,
                                                   ContactResolver& contactResolver) const = 0;

    virtual glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const = 0;
    virtual std::vector<int> getFurthestVertices(const glm::vec3& point) = 0;
    virtual glm::vec3 getVertexAtIndex(int index) = 0;
    virtual glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge,
                                            glm::vec3 normal) = 0;
};
