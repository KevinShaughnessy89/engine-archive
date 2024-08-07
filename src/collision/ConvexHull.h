#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"
#include "/home/kevinshaughnessy89/engine/src/collision/QuickHull/QuickHull.hpp"

class Plane;

struct HullVertex;
struct Face;

struct Edge {
    
    std::shared_ptr<HullVertex> start, end;
    std::shared_ptr<Face> left, right;
    std::shared_ptr<Edge> leftCW, leftCCW, rightCW, rightCCW;

   Edge(std::shared_ptr<HullVertex> s, std::shared_ptr<HullVertex> e)
        : start(s), end(e), left(nullptr), right(nullptr),
          leftCW(nullptr), leftCCW(nullptr), rightCW(nullptr), rightCCW(nullptr) {}

    bool operator==(const Edge& other) const {
        return start == other.start && end == other.end;
    }


    std::shared_ptr<Edge> nextEdge(std::shared_ptr<Face> face) {
        if (face == nullptr) {
            std::cerr << "Error: Null face passed to nextEdge" << std::endl;
            return nullptr;
        }
        if (face == left) {
            return leftCCW;
        } else if (face == right) {
            return rightCW;
        } else {
            std::cerr << "Error: Face " << face << " is neither left nor right for edge " << this << std::endl;
            return nullptr;
        }
}

    std::shared_ptr<Edge> prevEdge(std::shared_ptr<Face> face) {
        if (face == left) {
            return leftCW;  // Clockwise around the left face
        } else if (face == right) {
            return rightCCW;  // Counter-clockwise around the right face
        } else {
            // The provided face is not adjacent to this edge
            throw std::invalid_argument("The provided face is not adjacent to this edge");
        }
    }
};

struct Face {

    std::array<glm::vec3, 3> vertices;
    std::shared_ptr<Edge> edge;
    std::shared_ptr<Plane> plane;
    
    Face(glm::vec3 a, glm::vec3 b, glm::vec3 c) : vertices{a,b,c}{
        this->edge = edge;
        this->ID = nextID++;
        createFacePlane(a, b, c);
    }

    void createFacePlane(glm::vec3 a, glm::vec3 b, glm::vec3 c);

    size_t ID = 0;
    static size_t nextID;
};

struct HullVertex {

    glm::vec3 position;
    std::shared_ptr<Edge> edge;

    HullVertex(glm::vec3 position, std::shared_ptr<Edge> edge) {
        this->position = position;
        this->edge = edge;
        ID = nextID++;
    }
    
    size_t ID;
    static size_t nextID;

};

class ConvexHull : public Shape {
    public:
        ConvexHull(PhysicsObject& obj);
        quickhull::ConvexHull<float> hull;
        std::vector<size_t> indices;
        std::vector<std::shared_ptr<HullVertex>> vertices;
        std::vector<std::shared_ptr<Face>> m_faces;
        std::vector<std::shared_ptr<Edge>> m_edges;
        void generateQuickHull(PhysicsObject& obj);
        bool buildMeshComponents();
        void postProcessing();
        void mergeCoplanarFaces();
        bool addFace(size_t a, size_t b, size_t c);
        glm::vec3 currentCenter;
        glm::vec3 initialCenter;
        FeatureID getFeatureID(const glm::vec3& pointCoordinates) const override;
        void calculateCenter(PhysicsObject& obj);
        void update(PhysicsObject& obj) override;
        CollisionResult* collideWith(const Shape& other) const override;;
        CollisionResult* collideWithPlane(const Plane& sphere) const override;
        CollisionResult* collideWithAABB(const OBB& obb) const override;
        CollisionResult* intersectRay(const Ray& ray) const override;
        void populateContactManifold(const Shape& other, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithAABB(const OBB& obb, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold, const CollisionResult* result, ContactResolver& contactResolver) const override;
        void projectHullOntoAxis(const glm::vec3& axis, float& min, float& max) const;
        bool getPointPenetrationDepth(const glm::vec3& axis, const OBB& obb) const;
        bool faceAABBIntersection(const std::shared_ptr<Face> face, const OBB& obb, glm::vec3& intersectionPoint) const;
        bool edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint) const;
        float calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
                                        const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                        const glm::vec3& edge2Start, const glm::vec3& edge2End) const;
        float getPointPenetrationDepth(const OBB& obb, const glm::vec3& point, const glm::vec3& collisionNormal) const;
        float getHullPenetrationDepth(const glm::vec3& axis, const OBB& obb) const;
        glm::vec3 closestPointOnLineSegment(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd) const;
        float getFacePenetrationDepth(const glm::vec3& point, const std::shared_ptr<Face> face) const;
        bool isPointInsideFace(const glm::vec3& P, const std::shared_ptr<Face> face) const;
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