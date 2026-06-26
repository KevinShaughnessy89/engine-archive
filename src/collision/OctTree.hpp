#pragma once
#include "core/PrecompiledHeader.hpp"


#include <queue>
#include <deque>


class CollisionObject;
class AABB;

class OctTree {

    public:
        
        struct Node {
            AABBData& boundary;
            std::vector<CollisionObject*> objects;
            Node* children[8];
            
            Node(AABBData& b) : boundary(b) {
                for (int i = 0; i < 8; i++) {
                    children[i] = nullptr;
                }
            }
            std::vector<CollisionObject*>& getObjects() { return objects; }
        };

        Node* root;
        int maxDepth;
        int maxObjectsPerNode;

        OctTree(AABBData& worldBounds, int maxDepth = 8, int maxObjectsPerNode = 8)
            : root(new Node(worldBounds)), maxDepth(maxDepth), maxObjectsPerNode(maxObjectsPerNode) {}
            
        template <typename Iter>
        void insert(Iter begin, Iter end) {

            std::queue<CollisionObject*> objectQueue(std::deque<CollisionObject*>(begin, end));
            std::queue<Node*> nodeQueue;

            Node* currentNode = this->root;

            while (!objectQueue.empty()) {
                auto object = objectQueue.front();
                objectQueue.pop();
                if (currentNode->objects.size() < maxObjectsPerNode) {
                    insertRecursive(currentNode, object, this->maxDepth);
                } else {

                    if (nodeQueue.empty() && !currentNode->children[0]) {
                        subdivide(currentNode);
                        for (int i = 0; i < 8; i++) {
                            nodeQueue.push(currentNode->children[i]);
                        }
                    } else if (currentNode->children[0]) {
                        for (int i = 0; i < 8; i++) {
                            nodeQueue.push(currentNode->children[i]);
                        }
                    }

                    currentNode = nodeQueue.front();
                    nodeQueue.pop();

                }
            }
        }

        std::vector<CollisionObject*> query(const AABBData& area) const;
        std::vector<Node*> getNodes();
        

    private:
        void getNodesRecursive(Node* node, std::vector<Node*>& result);
        void insertRecursive(Node* node, CollisionObject* object, int depth);
        void subdivide(Node* node);
        void queryRecursive(const Node* node, const AABBData& area, std::vector<CollisionObject*>& result) const;
};
