#pragma once
#include "ContactDetails.hpp"

class OBBContactDetails : public ContactDetails {
public:
    const OBB* obb;
    OBBContactDetails(const OBB* obb) : obb(obb) {}
    // Pass the shape instead of just the data
    glm::vec3 calculateIntersectionNormal(const glm::vec3& intersectionPoint) const;
    glm::vec3 getOppositeEdgeCenter(const std::vector<glm::vec3>& points, const glm::vec3& normal) const override {}
    std::vector<int> getFurthestVertices(const glm::vec3& position) const override {}
    glm::vec3 getVertexAtIndex(int index) const override {}
    FeatureID getFeatureID(const glm::vec3& point) const override {}
};