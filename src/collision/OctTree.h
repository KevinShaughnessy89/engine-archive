#pragma once

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class CollisionObject;

class OctTree {
    public:
        struct AABB {
            glm::vec3 center;
            glm::vec3 halfExtents;

            AABB(const glm::vec3& c, const glm::vec3& he) : center(c), halfExtents(he) {}

            bool contains(const glm::vec3& point) const {
                return glm::all(glm::lessThanEqual(glm::abs(point - center), halfExtents));
            }

            bool intersects(const AABB& other) const {
                glm::vec3 distance = glm::abs(center - other.center);
                glm::vec3 sumHalfExtents = halfExtents + other.halfExtents;
                return glm::all(glm::lessThanEqual(distance, sumHalfExtents));
            }
        };

private:
    struct Node {
        AABB boundary;
        std::vector<CollisionObject*> objects;
        Node* children[8];
        
        Node(const AABB& b) : boundary(b) {}
    };

    Node* root;
    int maxDepth;
    int maxObjectsPerNode;

public:
    OctTree(const AABB& worldBounds, int maxDepth = 8, int maxObjectsPerNode = 8)
        : root(new Node(worldBounds)), maxDepth(maxDepth), maxObjectsPerNode(maxObjectsPerNode) {}

    void insert(CollisionObject* object);
    std::vector<CollisionObject*> query(const AABB& area) const;

private:
    void insertRecursive(Node* node, Object* object, int depth);
    void subdivide(Node* node);
    void queryRecursive(const Node* node, const AABB& area, std::vector<Object*>& result) const;
};