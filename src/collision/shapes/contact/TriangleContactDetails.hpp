#pragma once
#include "ContactDetails.hpp"

class TriangleContactDetails : public ContactDetails {
public:
    const Triangle* triangle;
    TriangleContactDetails(const Triangle* triangle) : triangle(triangle) {}
    glm::vec3 calculateIntersectionNormal(const glm::vec3& intersectionPoint) const override;    float calculatePenetrationDepth(const CollisionResult* collisionData) const override {}
    glm::vec3 getOppositeEdgeCenter(const std::vector<glm::vec3>& points, const glm::vec3& normal) const override {}
    std::vector<int> getFurthestVertices(const glm::vec3& position) const override {}
    glm::vec3 getVertexAtIndex(int index) const override {}
    FeatureID getFeatureID(const glm::vec3& point) const override {}
};