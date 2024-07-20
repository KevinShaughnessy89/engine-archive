#ifndef _BOUNDINGBOX
#define _BOUNDINGBOX

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

class Plane;
class Ray;
class Shape;
struct ContactManifold;
class DynamicObject;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

namespace std {
    template<>
    struct hash<FeatureID> {
        size_t hash(const FeatureID& id) const {
            return hash<underlying_type_t<FeatureID>>{}(static_cast<underlying_type_t<FeatureID>>(id));
        }
    };
}

class OBB : public Shape {
    public:
            std::vector<glm::vec3> initialCorners;
            std::vector<glm::vec3> currentCorners;
            glm::vec3 initialCenter;
            glm::vec3 currentCenter;
            static const std::vector<std::pair<int, int>> edgeIndices;
            static const std::vector<EdgeSet> oppositeFaceIndices;
            std::vector<glm::vec3> getEdges() const;
            float r[3];
            float min[3];
            float max[3];
            OBB();
            OBB(PhysicsObject& obj);
            void update(PhysicsObject& obj) override;
            FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
            glm::vec3 calculateLocalCoordinates(const glm::vec3& P);
            CollisionResult collideWith(const Shape& other) const override;
            CollisionResult collideWithPlane(const Plane& plane) const override;
            CollisionResult collideWithAABB(const OBB& other) const override;
            CollisionResult intersectRay(const Ray& other) const override;
            void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const override;
            void populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult& result) const override;
            void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const override;
            void printData();
            void projectAABBOntoAxis(const glm::vec3& axis, float& max, float& min) const;
            bool containsPoint(const glm::vec3& point) const;
            glm::vec3 calculateIntersectionNormal(const glm::vec3& worldPoint) const override;
            glm::vec3 getOppositeEdgeCenter(const glm::vec3& contact1, const glm::vec3& contact2, glm::vec3 const normal) const override;
            std::vector<int> getFurthestVertices(const glm::vec3& point) const override;
            glm::vec3 getVertexAtIndex(const int index) const override;
            int getVertexCount() const override {return currentCorners.size();}
};

#endif