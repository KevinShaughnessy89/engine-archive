#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

struct Face {
    int vertices[3]; 
    glm::vec3 normal;                

    Face(int a, int b, int c) : vertices{a, b, c} {}

    bool operator==(const Face& other) const {
        return vertices[0] == other.vertices[0] && vertices[1] == other.vertices[1] 
        && vertices[2] == other.vertices[2];
    }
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
        bool isOutsideOctahedron(const glm::vec3& p, const std::vector<glm::vec3>& extremePoints);
        std::vector<glm::vec3> cullPoints(const std::vector<glm::vec3>& points);
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
        void calculateCenter(PhysicsObject& obj);
        bool isFaceVisible(const Face& face, const glm::vec3& point) const;
        //const std::vector<Face>& getFaces() const;
        //const std::vector<glm::vec3>& getVertices() const;
        bool isPointInsideFace(const glm::vec3& P, const Face& face) const;
        //glm::vec3 getCenter() const;
        //double getVolume() const;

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
        bool faceAABBIntersection(const Face& face, const OBB& obb, glm::vec3& intersectionPoint) const;
        bool edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint) const;
        float calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
                                        const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                        const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        float getPointPenetrationDepth(const OBB& obb, const glm::vec3& point, const glm::vec3& collisionNormal) const;
        float getHullPenetrationDepth(const glm::vec3& axis, const OBB& obb) const;
        glm::vec3 closestPointOnLineSegment(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd) const;
        float getFacePenetrationDepth(const glm::vec3& point, const Face& face) const;
        Face createFace(int a, int b, int c);
        glm::vec3 calculateNormal(int a, int b, int c) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& point) const override;
        glm::vec3 calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End, const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        int findInitialPoint() const;
        int findSecondPoint(int firstPoint);
        int findThirdPoint(int firstPoint, int secondPoint);
        int pointFurthestFromFace(const Face& initialFace);
        std::pair<int, int> minmax(int a, int b);
        int findMostDistantPoint(int a, int b) const;
        void addEdges(const Face& face);
        void removeEdges(const Face& face);
        std::vector<int> getFurthestVertices(const glm::vec3& point) const override {}
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 getVertexAtIndex(const int index) const override {}
        int getVertexCount() const override {return points.size();}
        //bool isVisible(int pointIndex, const Face& face) const;
        //void removeInternalFaces();
        
};

#endif