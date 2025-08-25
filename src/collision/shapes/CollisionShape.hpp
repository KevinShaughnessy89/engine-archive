#ifndef _SHAPE
#define _SHAPE

#include "collision/shapes/GeometricData.hpp"
#include "collision/shapes/geometry/ContactGeometry.hpp"
#include "core/PrecompiledHeader.hpp"

class Plane;
class OBB;
class AABB;
class PhysicsObject;
class Sphere;
class Ray;
class ConvexHull;
struct ContactManifold;
struct CollisionResult;
class ContactResolver;
class ShaderProgram;
class Triangle;
class Model;

enum class CollisionType {
    ConvexHull,
    AABB,
    OBB,
    Sphere,
    TerrainTriangle,
    Plane,
    Triangle,
};

class CollisionShape : public ContactGeometry {
   public:
    glm::vec3 initialCenter;
    glm::vec3 currentCenter;
    glm::vec3 previousCenter;
    glm::vec3 min;
    glm::vec3 max;

    CollisionShape() {}
    CollisionShape(glm::vec3 initialCenter);
    virtual void defineBoundingVolume(GeometricData geoData) = 0;
    virtual void update(Model* model) = 0;
    virtual void render(const ShaderProgram* shader) = 0;

    virtual CollisionResult* collideWith(const CollisionShape* other) const = 0;
    virtual CollisionResult* collideWithPlane(const Plane* plane) const = 0;
    virtual CollisionResult* collideWithAABB(const AABB* other) const = 0;
    virtual CollisionResult* collideWithTriangle(const Triangle* triangle) const = 0;
    virtual CollisionResult* intersectRay(const Ray* ray) const = 0;
    virtual CollisionResult* collideWithOBB(const OBB* obb) const = 0;
    virtual CollisionResult* collideWithSphere(const Sphere* sphere) const = 0;
    virtual CollisionResult* collideWithConvexHull(const ConvexHull* hull) const = 0;

    virtual void populateContactManifold(const CollisionShape* other, ContactManifold& manifold,
                                         const CollisionResult* result,
                                         ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithOBB(const OBB* obb, ContactManifold& manifold,
                                                const CollisionResult* result,
                                                ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithAABB(const AABB* aabb, ContactManifold& manifold,
                                                 const CollisionResult* result,
                                                 ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithPlane(const Plane* plane, ContactManifold& manifold,
                                                  const CollisionResult* result,
                                                  ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithConvexHull(const ConvexHull& convexHull,
                                                       ContactManifold& manifold,
                                                       const CollisionResult* result,
                                                       ContactResolver& contactResolver) const = 0;
    virtual void populateContactManifoldWithTriangle(const Triangle& triangle,
                                                     ContactManifold& manifold,
                                                     const CollisionResult* result,
                                                     ContactResolver& contactResolver) const = 0;

    virtual void populateContactManifoldWithSphere(const Sphere* sphere, ContactManifold& manifold,
                                                   const CollisionResult* result,
                                                   ContactResolver& contactResolver) const = 0;

    virtual glm::vec3 calculateContactNormal(const glm::vec3 intersectionPoint) const = 0;
    virtual std::vector<int> getFurthestVertices(const glm::vec3& point) = 0;
    virtual glm::vec3 getVertexAtIndex(int index) = 0;
    virtual glm::vec3 getOppositeEdgeCenter(std::pair<glm::vec3, glm::vec3> edge,
                                            glm::vec3 normal) = 0;

    static CollisionType createType(const std::string& typeStr);
    static std::string toString(const CollisionType type);
};

#endif