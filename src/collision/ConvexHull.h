#ifndef _CONVEXHULL
#define _CONVEXHULL
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"

struct Face {
    std::vector<int> vertexIndices;  // Indices of vertices forming this face
    glm::vec3 normal;                // Normal vector of the face

    Face(int a, int b, int c) : vertexIndices{a, b, c} {}
};

class ConvexHull : public Shape {
    public:
        ConvexHull(PhysicsObject& obj);
        std::vector<glm::vec3> points;
        std::vector<Face> faces;
        void generate();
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
        void populateContactManifold(const Shape& other, ContactManifold& manifold) const override;
        void populateContactManifoldWithAABB(const AABB& aabb, ContactManifold& manifold) const override;
        void populateContactManifoldWithPlane(const Plane& plane, ContactManifold& manifold) const override;
   
        std::vector<glm::vec3> m_vertices;
        std::vector<Face> m_faces;
        
        Face createFace(int a, int b, int c);
        glm::vec3 calculateNormal(int a, int b, int c) const;
        int findInitialPoint() const;
        int findSecondPoint(int firstPoint);
        int findThirdPoint(int firstPoint, int secondPoint);
        int findMostDistantPoint(const Face& face, const glm::vec3& normal) const;
        //bool isVisible(int pointIndex, const Face& face) const;
        //void removeInternalFaces();
        
};

#endif