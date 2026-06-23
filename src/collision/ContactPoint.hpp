#pragma once

struct ContactPoint {
    ContactPoint();
    ContactPoint(glm::vec3 position, glm::vec3 normal, float penetrationDepth)
        : position(position), normal(normal), penetrationDepth(penetrationDepth) {}
    glm::vec3 position;
    glm::vec3 normal;
    float penetrationDepth;
    float frictionCoefficient;
    // FeatureID idBodyA;
    // FeatureID idBodyB;
    int numFrames = 0;

    bool operator==(const ContactPoint& other) const;
    size_t hash() const;
};