#include "OctTree.hpp"

void OctTree::insert(const CollisionObject* object) {
    insertRecursive(root.get(), object, 0);
}

std::vector<CollisionObject*> query(const CollisionAABB& area) const {
        std::vector<CollisionObject*> result;
        queryRecursive(root.get(), area, result);
        return result;
    }

std::vector<Node*> getNodes() {

    std::vector<Node*> result;

    getNodesRecursive(this, result);

    return result;
}

void getNodeRecursive(Node* node, std::vector<Node*>& result) {
    
    if (node->objects.size() == 0 && children[0] == nullptr) {
        return;
    }

    results.push_back(this);
    
    for (int i = 0; i < 8; i++) {
        getNodeRecursive(node->children[i], result);
    }

}

void OctTree::insertRecursive(Node* node, const CollisionObject* object, int depth) {
    if (!node->boundary.intersects(object->getBoundingBox())) {
        return;
    }

    if (depth >= maxDepth || node->objects.size() < maxObjectsPerNode) {
        node->objects.push_back(object);
        return;
    }
    // consider only creating a node if there are objects to put into it
    if (node->children[0] == nullptr) {
        subdivide(node);
    }

    for (int i = 0; i < 8; ++i) {
        insertRecursive(node->children[i].get(), object, depth + 1);
    }
}

void OctTree::subdivide(Node* node) {
    glm::vec3 quarterSize = node->boundary.halfExtents * 0.5f;
    for (int i = 0; i < 8; ++i) {
        glm::vec3 newCenter = node->boundary.center;
        newCenter.x += ((i & 1) ? quarterSize.x : -quarterSize.x);
        newCenter.y += ((i & 2) ? quarterSize.y : -quarterSize.y);
        newCenter.z += ((i & 4) ? quarterSize.z : -quarterSize.z);
        
        node->children[i] = new Node(CollisionAABB(newCenter, quarterSize));
    }

    // Redistribute existing objects to children
    for (CollisionObjectObject* obj : node->objects) {
        for (int i = 0; i < 8; ++i) {
            if (node->children[i]->boundary.intersects(obj->getBoundingBox())) {
                node->children[i]->objects.push_back(obj);
            }
        }
    }
    node->objects.clear();
}

void OctTree::queryRecursive(const Node* node, const CollisionAABB& area, std::vector<CollisionObject*>& result) const {
    if (!node->boundary.intersects(area)) {
        return;
    }

    for (Object* obj : node->objects) {
        if (area.intersects(obj->getBoundingBox())) {
            result.push_back(obj);
        }
    }

    for (int i = 0; i < 8; ++i) {
        if (node->children[i]) {
            queryRecursive(node->children[i].get(), area, result);
        }
    }
}