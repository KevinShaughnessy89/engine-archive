#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include <queue>

struct Face {
    int vertices[3]; 
    glm::vec3 normal;
    std::pair<int,int> edges[3];               
    Face(int a, int b, int c) : vertices{a, b, c} {}

    bool operator==(const Face& other) const {
        return vertices[0] == other.vertices[0] && vertices[1] == other.vertices[1] 
        && vertices[2] == other.vertices[2];
    }

    bool operator<(const Face& other) const {
        return vertices[0] < other.vertices[0] && vertices[1] < other.vertices[1] 
        && vertices[2] < other.vertices[2];    }
};

class OctTreeNode {

    public:
        OctTreeNode(const glm::vec3& center, float size, std::vector<glm::vec3>& points, std::vector<int>& pointsIndices) 
        : center(center), size(size), points(points), pointsIndices(pointsIndices){
            for (int i = 0; i < 8; i++) {
                children[i] = nullptr;
            }
        }
        std::vector<glm::vec3>& points;
        std::vector<int>& pointsIndices;
        static int numNodes;
        static const int MAX_POINTS = 24;
        glm::vec3 center;
        float size;
        int octTreePoints[MAX_POINTS];
        int numPoints = 0;
        void insert(int point);
        void subdivide();
        OctTreeNode* find(int point);
        bool isPointInside(int point);
        int getOctantIndex(int point) const;
        OctTreeNode* children[8];
        //void printTree(int depth) const;
};

class ConvexHull : public Shape {
    public:
        ConvexHull(PhysicsObject& obj);
        OctTreeNode* octTreeRoot;
        float octTreeRange;
        std::vector<glm::vec3> points;
        std::vector<int> pointsIndices;
        std::vector<int> processedPoints;
        glm::vec3 currentCenter;
        glm::vec3 initialCenter;
        std::vector<Face*> m_faces;
        std::set<std::pair<int,int>> m_edges;
        std::vector<glm::vec3> faceRenderData;
        std::vector<glm::vec3> normalRenderData;
        int getFurthestPoint(Face* face, OctTreeNode* node);
        void buildOctTree();
        void generate();
        void processFaces(std::vector<Face*>& initialFaces);
        bool isSurfaceFace(Face* currentFace);
        bool verifyConvexHull();
        std::vector<Face*> expandFace(Face* currentFace);
        void discardPoints(Face* face);
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
        void calculateCenter(PhysicsObject& obj);
        bool isFaceVisible(const Face* face, const glm::vec3& point) const;
        bool isPointInsideFace(const glm::vec3& P, const Face* face) const;
        //double getVolume() const;

        void update(PhysicsObject& obj) override;
        CollisionResult collideWith(const Shape& other) const override;;
        CollisionResult collideWithPlane(const Plane& sphere) const override;
        CollisionResult collideWithAABB(const OBB& obb) const override;
        CollisionResult intersectRay(const Ray& ray) const override;
        void enforceOutwardNormal(Face* face);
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
        glm::vec3 calculateNormal(int a, int b, int c) const;
        glm::vec3 calculateIntersectionNormal(const glm::vec3& point) const override;
        glm::vec3 calculateEdgeEdgeNormal(const glm::vec3& edge1Start, const glm::vec3& edge1End, const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        int findInitialPoint() const;
        int findSecondPoint(int firstPoint);
        void addEdges(Face* face);
        int findFourthPoint(const Face* initialFace);
        int findThirdPoint(int firstPoint, int secondPoint) const;
        glm::vec3 getNextVertex();
        void render(const ShaderProgram* shader, AssetType assetType) override;
        std::vector<int> getFurthestVertices(const glm::vec3& positon) const;
        std::pair<int, int> minmax(int a, int b);
        glm::vec3 getOppositeEdgeCenter(const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal) const override {}
        glm::vec3 getVertexAtIndex(const int index) const override {}
        int getVertexCount() const override {return points.size();}
        
};

#endif