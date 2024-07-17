#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

struct Face {
    int a, b. c;  // Indices of vertices forming this face
    glm::vec3 normal;                // Normal vector of the face

    Face(int a, int b, int c) : vertexIndices{a, b, c} {}
};

class ConvexHull : public Shape {
    public:
        ConvexHull(PhysicsObject& obj);
        std::vector<glm::vec3> points;
        glm::vec3 currentCenter;
        glm::vec3 initialCenter;
        std::vector<Face> m_faces;
        std::set<std::pair<int,int>> m_edges;
        void generate();
        void calculateCenter(PhysicsObject& obj);
        bool isFaceVisible(const Face& face, const glm::vec3& point) const;
        //const std::vector<Face>& getFaces() const;
        //const std::vector<glm::vec3>& getVertices() const;
        bool isPointInsideFace(const glm::vec3& P, const Face& face, const ConvexHull& hull);
        //glm::vec3 getCenter() const;
        //double getVolume() const;

        void update(PhysicsObject& obj) override;
        CollisionResult collideWith(const Shape& other) const override;;
        CollisionResult collideWithPlane(const Plane& sphere) const override;
        CollisionResult collideWithAABB(const AABB& aabb) const override;
        CollisionResult intersectRay(const Ray& ray) const override;
        void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult& result) const override;
        void populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold, const CollisionResult& result) const override;
        void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult& result) const override;
        void projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const;
        bool getPenetrationDepth(const glm::vec3& axis, const AABB& aabb);
        bool faceAABBIntersection(const Face& face, const AABB& aabb, glm::vec3& intersectionPoint) const;
        bool edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint) const;
        float calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
                                        const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                        const glm::vec3& edge2Start, const glm::vec3& edge2End);
        float getPointPenetrationDepth(const AABB& aabb, const glm::vec3& point, const glm::vec3& collisionNormal) const;
        float getHullPenetrationDepth(const glm::vec3& axis, const AABB& aabb);
        glm::vec3 closestPointOnLineSegment(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd);
        float getFacePenetrationDepth(const glm::vec3& point, const Face& face);
        Face createFace(int a, int b, int c);
        glm::vec3 calculateNormal(int a, int b, int c) const;
        glm::vec3 calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End, const glm::vec3& edge2Start, const glm::vec3& edge2End);
        int findInitialPoint() const;
        int findSecondPoint(int firstPoint);
        int findThirdPoint(int firstPoint, int secondPoint);
        int findMostDistantPoint(int a, int b) const;
        void addEdges(const Face& face);
        void removeEdges(const Face& face);
        //bool isVisible(int pointIndex, const Face& face) const;
        //void removeInternalFaces();
        
};

#endif