#include "BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"

AABB::AABB() {
    for (int i = 0; i < 7; i++) {
        originalCorners.push_back(glm::vec3(0.0f, 0.0f, 0.0f));
        corners.push_back(glm::vec3(0.0f, 0.0f, 0.0f));
    }
}

//     6----7
//    /|   /|
//   2----3 |
//   | 4--|-5
//   |/   |/
//   0----1
AABB::AABB(PhysicsObject& obj) : AABB() {
    // this function creates memory leaks
    if (obj.objectModel != NULL) {
        float* max = obj.objectModel->getMaxCoordinates();
        float* min = obj.objectModel->getMinCoordinates();

        for (int i = 0; i < 3; i++) {
            this->max[i] = max[i];
            this->min[i] = min[i];
        }
        // Calculate the range for each axis
        float rangeX = (max[0] - min[0]);
        float rangeY = (max[1] - min[1]);
        float rangeZ = (max[2] - min[2]);

        // Calculate the center using the actual range
        glm::vec3 center = glm::vec3(
            (max[0] + min[0]) / 2.0f,
            (max[1] + min[1]) / 2.0f,
            (max[2] + min[2]) / 2.0f
        );
        
        // Calculate half-width extents using the range
        this->r[0] = rangeX / 2.0f;
        this->r[1] = rangeY / 2.0f;
        this->r[2] = rangeZ / 2.0f;
        this->center = center;

        originalCorners[0] = glm::vec3(-r[0], -r[1], -r[2]);
        originalCorners[1] = glm::vec3( r[0], -r[1], -r[2]);
        originalCorners[2] = glm::vec3(-r[0],  r[1], -r[2]);
        originalCorners[3] = glm::vec3( r[0],  r[1], -r[2]);
        originalCorners[4] = glm::vec3(-r[0], -r[1],  r[2]);
        originalCorners[5] = glm::vec3( r[0], -r[1],  r[2]);
        originalCorners[6] = glm::vec3(-r[0],  r[1],  r[2]);
        originalCorners[7] = glm::vec3( r[0],  r[1],  r[2]); 
    }
}

void AABB::update(PhysicsObject& obj) {
    corners = originalCorners; // gotta reset so model matrix transformation don't over accumulate.
    for (int i = 0; i < this->corners.size(); i++) {
        this->corners[i] = glm::vec3(obj.modelMatrix * glm::vec4(this->corners[i], 1.0f));
    }
    glm::vec3 worldMin = this->corners[0];
    glm::vec3 worldMax = this->corners[0];
    for (const auto& corners : this->corners) {
        worldMin = glm::min(worldMin, corners);
        worldMax = glm::max(worldMax, corners);
    }
    for (int i = 0; i < 3; i++) {
        this->min[i] = worldMin[i];
        this->max[i] = worldMax[i];
    }
    this->center = glm::vec3(obj.modelMatrix * glm::vec4(this->center, 1.0f));
}

CollisionResult AABB::isColliding(const Shape& other) const {
    return other.isColliding(*this);
}

CollisionResult AABB::isColliding(const AABB& other) const {
    CollisionResult result;
    if (std::abs(other.center.x - this->center.x) > (other.r[0] + this->r[0])) { 
        return {false, {}};
    }
    if (std::abs(other.center.y - this->center.y) > (other.r[1] + this->r[1])) {
        return {false, {}};
    }
    if (std::abs(other.center.z - this->center.z) > (other.r[2] + this->r[2])) {
        return {false, {}};
    }
    return {true, {}};
}

CollisionResult AABB::isColliding(const Plane& plane) const {
    float rProj = (std::abs(plane.normal.x) * this->r[0] + std::abs(plane.normal.y) * this->r[1]
                   + std::abs(plane.normal.z) * this->r[2]);
    float distance = glm::dot(plane.normal, this->center) - plane.offset;
    bool result = std::abs(distance) <= rProj;

    return {result, {}};
}
