#pragma once

#include "core/PrecompiledHeader.hpp"

class CollisionObject;
class CollisionAABB;

class OctTree {

    public:
        
        struct Node {
            CollisionAABB* boundary;
            std::vector<CollisionObject*> objects;
            Node* children[8];
            
            Node(CollisionAABB* b) : boundary(b) {}
            std::vector<CollisionObject*>& getObjects() { return objects; }
        };

        Node* root;
        int maxDepth;
        int maxObjectsPerNode;

        OctTree(CollisionAABB* worldBounds, int maxDepth = 8, int maxObjectsPerNode = 8)
            : root(new Node(worldBounds)), maxDepth(maxDepth), maxObjectsPerNode(maxObjectsPerNode) {}

        void insert(const CollisionObject* object);
        std::vector<CollisionObject*> query(CollisionAABB* area) const;
        std::vector<Node*> getNodes();
        

    private:
    void getNodeRecursive(Node* node, std::vector<Node*>& result);
        void insertRecursive(Node* node, const CollisionObject* object, int depth);
        void subdivide(Node* node);
        void queryRecursive(const Node* node, const CollisionAABB* area, std::vector<CollisionObject*>& result) const;
};