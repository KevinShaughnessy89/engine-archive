#include "OctTree.h"

void OctTree::insert(CollisionObject* object) {
    insertRecursive(root.get(), object, 0);
}

std::vector<CollisionObject*> query(const AABB& area) const {
        std::vector<CollisionObject*> result;
        queryRecursive(root.get(), area, result);
        return result;
    }

    void OctTree::insertRecursive(Node* node, CollisionObject* object, int depth) {
    if (!node->boundary.intersects(object->getBoundingBox())) {
        return;
    }

    if (depth >= maxDepth || node->objects.size() < maxObjectsPerNode) {
        node->objects.push_back(object);
        return;
    }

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
        
        node->children[i] = new Node(AABB(newCenter, quarterSize));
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

void OctTree::queryRecursive(const Node* node, const AABB& area, std::vector<CollisionObject*>& result) const {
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