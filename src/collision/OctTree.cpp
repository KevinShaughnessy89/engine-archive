#include "OctTree.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/CollisionObject.hpp"

void OctTree::insert(std::vector<CollisionObject*> objects) {

    std::queue<CollisionObject*> objectQueue(std::dequeu<CollisionObject*>(objects.begin(), objects.end()));
    std::queue<Node*> nodeQueue;
    Node* currentNode = this->root;

    while (!objectQueue.empty()) {
        auto object = stack.pop();
        if (currentNode->objects.size() < maxObjectsPerNode) {
            insertRecursive(currentNode, object);
        } else {
            nodeQueue.pop();

            if (nodeQueue.empty() && !currentNode->children[0]) {
                subdivide(currentNode);
                for (int i = 0; i < 8; i++) {
                    nodeQueue.push(currentNode->children[i])
                }
            } else if (currentNode->children[0]) {
                for (int i = 0; i < 8; i++) {
                    nodeQueue.push(currentNode->children[i]);
                }
            }

            currentNode = nodeQueue.pop();
        }
    }
}

std::vector<CollisionObject*> OctTree::query(const AABB* area) const {
        std::vector<CollisionObject*> result;
        queryRecursive(root, area, result);
        return result;
    }

std::vector<OctTree::Node*> OctTree::getNodes() {

    std::vector<Node*> result;

    getNodesRecursive(this->root, result);

    return result;
}

void OctTree::getNodesRecursive(Node* node, std::vector<Node*>& result) {
    
    if (node->objects.size() == 0 && node->children[0] == nullptr) {
        return;
    }

    result.push_back(node);
    
    for (int i = 0; i < 8; i++) {
        getNodesRecursive(node->children[i], result);
    }

}

void OctTree::insertRecursive(Node* node, CollisionObject* object, int depth) {
    if (!node->boundary->collideWith(object->getPartitionVolume())) {
        return;
    }

    if (depth >= maxDepth || node->objects.size() < maxObjectsPerNode) {
        node->objects.push_back(object);
        return;
    }
}

void OctTree::subdivide(Node* node) {
    glm::vec3 quarterSize = node->boundary->halfExtents * 0.5f;
    for (int i = 0; i < 8; ++i) {
        glm::vec3 newCenter = node->boundary->currentCenter;
        newCenter.x += ((i & 1) ? quarterSize.x : -quarterSize.x);
        newCenter.y += ((i & 2) ? quarterSize.y : -quarterSize.y);
        newCenter.z += ((i & 4) ? quarterSize.z : -quarterSize.z);
        
        AABB* newAABB = new AABB(newCenter, quarterSize);
        Node* newChild = new Node(newAABB);
        node->children[i] = newChild;
    }

    // Redistribute existing objects to children
    for (CollisionObject* obj : node->objects) {
        for (int i = 0; i < 8; ++i) {
            if (node->children[i]->boundary->collideWith(obj->getPartitionVolume())) {
                node->children[i]->objects.push_back(obj);
            }
        }
    }
    node->objects.clear();
}

void OctTree::queryRecursive(const Node* node, const AABB* area, std::vector<CollisionObject*>& result) const {
    if (!node->boundary->collideWith(area)) {
        return;
    }

    for (const auto& obj : node->objects) {
        if (area->collideWith(obj->getPartitionVolume())) {
            result.push_back(obj);
        }
    }

    for (int i = 0; i < 8; ++i) {
        if (node->children[i]) {
            queryRecursive(node->children[i], area, result);
        }
    }
}