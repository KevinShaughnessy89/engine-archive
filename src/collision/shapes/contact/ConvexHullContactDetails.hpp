#pragma once
#include "ContactDetails.hpp"

class ConvexHullContactDetails : public ContactDetails {
public:
    const ConvexHull* hull;
    ConvexHullContactDetails(const ConvexHull* hull) : hull(hull) {}
    glm::vec3 calculateIntersectionNormal(const glm::vec3& intersectionPoint) const override {}
    float calculatePenetrationDepth(const CollisionResult* collisionData) const override {}
    glm::vec3 getOppositeEdgeCenter(const std::vector<glm::vec3>& points, const glm::vec3& normal) const override {}
    std::vector<int> getFurthestVertices(const glm::vec3& position) const override {}
    glm::vec3 getVertexAtIndex(int index) const override {}
    FeatureID getFeatureID(const glm::vec3& point) const override {}
};

// float ConvexHull::calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
//                                         const glm::vec3& edge1Start, const glm::vec3& edge1End,
//                                         const glm::vec3& edge2Start, const glm::vec3& edge2End) const {
//     float dist1 = glm::distance(intersectionPoint, closestPointOnLineSegment(intersectionPoint, edge1Start, edge1End));
//     float dist2 = glm::distance(intersectionPoint, closestPointOnLineSegment(intersectionPoint, edge2Start, edge2End));
//     return std::min(dist1, dist2);
// }

// float ConvexHull::getHullPenetrationDepth(const glm::vec3& axis, const OBB* obb) const {
//     float minA = 0, maxA = 0, minB = 0, maxB = 0;
//     projectHullOntoAxis(axis, minA, maxA);
//     obb->projectAABBOntoAxis(axis, minB, maxB);

//     return std::min(maxA - minB, maxB - minA);
// }

// float ConvexHull::getPointPenetrationDepth(const OBB* obb, const glm::vec3& point, const glm::vec3& collisionNormal) const {
//     float min, max;
//     float hullProjection = glm::dot(point, collisionNormal);
//     obb->projectAABBOntoAxis(collisionNormal, min, max);

//     float penetrationMax = max - hullProjection;
//     float penetrationMin = hullProjection - min;

//     return std::max({0.0f, penetrationMax, penetrationMin});
// }
