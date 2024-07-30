#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/QuickHull/QuickHull.hpp"

struct Face {

    glm::vec3 position;
    glm::vec3 vertices[3];
    glm::vec3 normal;
    std::pair<int,int> edges[3];               
    Face(glm::vec3 a, glm::vec3 b, glm::vec3 c) : vertices{a, b, c} {}

    bool operator==(const Face& other) const {
        return vertices[0] == other.vertices[0] && vertices[1] == other.vertices[1] 
        && vertices[2] == other.vertices[2];
    }

};

class ConvexHull : public Shape {
    public:
        ConvexHull(PhysicsObject& obj);
        quickhull::ConvexHull<float> hull;
        std::vector<glm::vec3> vertices;
        std::vector<size_t> indices;
        std::vector<Face*> m_faces;
        std::vector<std::pair<int,int>> m_edges;
        void generateQuickHull(PhysicsObject& obj);
        glm::vec3 currentCenter;
        glm::vec3 initialCenter;
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
        void calculateCenter(PhysicsObject& obj);
        void update(PhysicsObject& obj) override;
        CollisionResult collideWith(const Shape& other) const override;;
        CollisionResult collideWithPlane(const Plane& sphere) const override;
        CollisionResult collideWithAABB(const OBB& obb) const override;
        CollisionResult intersectRay(const Ray& ray) const override;
        void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult& result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result, ContactResolver& contactResolver) const override;
        void projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const;
        bool getPointPenetrationDepth(const glm::vec3& axis, const OBB& obb) const;
        bool faceAABBIntersection(const Face* face, const OBB& obb, glm::vec3& intersectionPoint) const;
        bool edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint) const;
        float calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
                                        const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                        const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        float getPointPenetrationDepth(const OBB& obb, const glm::vec3& point, const glm::vec3& collisionNormal) const;
        float getHullPenetrationDepth(const glm::vec3& axis, const OBB& obb) const;
        glm::vec3 closestPointOnLineSegment(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd) const;
        float getFacePenetrationDepth(const glm::vec3& point, const Face* face) const;
        bool isPointInsideFace(const glm::vec3& P, const Face* face) const;
        glm::vec3 calculateNormal(const glm::vec3 a, const glm::vec3 b, const glm::vec3 c) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3&  point) const override;
        glm::vec3 calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End, const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        void render(const ShaderProgram* shader, AssetType assetType) override;
        std::vector<int> getFurthestVertices(const glm::vec3& positon) const;
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 getVertexAtIndex(const int index) const override {}
        int getVertexCount() const override {return indices.size();}
        
};

#endif