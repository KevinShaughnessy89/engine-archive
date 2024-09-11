#ifndef _SHAPE
#define _SHAPE

#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/geometry/GeometryObject.hpp"

class Plane;
class OBB;
class CollisionAABB;
class PhysicsObject;
class Sphere;
class Ray;
class ConvexHull;
struct ContactManifold;
struct CollisionResult;
class ContactResolver;
class ShaderProgram;
class Triangle;
class ContactDetails;

enum class CollisionType {
    ConvexHull,
    AABB,
    OBB,
    Sphere,
    TerrainTriangle,
    Plane,
    Triangle,
};

class CollisionShape {
    public:
        glm::vec3 initialCenter;
        glm::vec3 currentCenter;
        glm::vec3 min;
        glm::vec3 max;
        virtual void initCalculators() = 0;
        virtual void defineBoundingVolume(Model* objectModel) = 0;
        virtual void update(PhysicsObject* obj) = 0;
        virtual void render(const ShaderProgram* shader) = 0;
        static CollisionType createType(const std::string& typeStr);
        static std::string toString(const CollisionType type);

        CollisionDetector* collisionCalc;
        ContactDetails* contactCalc;
        GeometryCalculator* geometryCalc;

};

 #endif