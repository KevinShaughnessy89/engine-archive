#pragma once

#include "core/PrecompiledHeader.hpp"

class CollisionObject;
class AABB;

class OctTree {

    public:
        
        struct Node {
            AABB* boundary;
            std::vector<CollisionObject*> objects;
            Node* children[8];
            
            Node(AABB* b) : boundary(b) {
                for (int i = 0; i < 8; i++) {
                    children[i] = nullptr;
                }
            }
            std::vector<CollisionObject*>& getObjects() { return objects; }
        };

        Node* root;
        int maxDepth;
        int maxObjectsPerNode;

        OctTree(AABB* worldBounds, int maxDepth = 8, int maxObjectsPerNode = 8)
            : root(new Node(worldBounds)), maxDepth(maxDepth), maxObjectsPerNode(maxObjectsPerNode) {}

        void insert(CollisionObject* object);
        std::vector<CollisionObject*> query(const AABB* area) const;
        std::vector<Node*> getNodes();
        

    private:
        void getNodesRecursive(Node* node, std::vector<Node*>& result);
        void insertRecursive(Node* node, CollisionObject* object, int depth);
        void subdivide(Node* node);
        void queryRecursive(const Node* node, const AABB* area, std::vector<CollisionObject*>& result) const;
};