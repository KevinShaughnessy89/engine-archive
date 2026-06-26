#pragma once
#include "core/PrecompiledHeader.hpp"
#include "collision/CollisionAliases.hpp"

class ConvexHull;
class OBB;
class AABB;
class ConvexHull;
struct CollisionResult;
class Triangle;

class ConvexHullContactDetails {
    public:
        ConvexHullContactDetails() {}
        static glm::vec3 calculateContactNormal(ConvexHull* hull, const glm::vec3& intersectionPoint);
        static float calculatePenetrationDepth(ConvexHull* hull, const CollisionResultPtr collisionData);
        static glm::vec3 getOppositeEdgeCenter(ConvexHull* hull, const std::vector<glm::vec3>& points, const glm::vec3& normal);
        static std::vector<int> getFurthestVertices(ConvexHull* hull, const glm::vec3& position);
        static glm::vec3 getVertexAtIndex(ConvexHull* hull, int index);
        // static FeatureID getFeatureID(ConvexHull* hull, const glm::vec3& point);
        static bool faceAABBIntersection(const Triangle* face, const AABB* aabb);
        static bool edgeEdgeIntersection(const glm::vec3& p1, const glm::vec3& p2, const glm::vec3& p3, const glm::vec3& p4, glm::vec3& intersectionPoint);
        static float getPointPenetrationDepth(const ConvexHull* hull, const OBBData& obb, const glm::vec3& point, const glm::vec3& collisionNormal);
        static float calculatePenetrationDepthOBB(const ConvexHull* hull, const OBBData& obb);
        static float calculatePenetrationAlongAxisOBB(const ConvexHull* hull, const OBBData& obb, const glm::vec3& axis);
        static float calculatePenetrationDepthAABB(const ConvexHull* hull, const AABB* aabb);
        static float calculatePenetrationAlongAxisAABB(const ConvexHull* hull, const AABB* aabb, const glm::vec3& axis);
        static float calculateEdgeEdgePenetrationDepth(const glm::vec3& intersectionPoint,
                                                const glm::vec3& edge1Start, const glm::vec3& edge1End,
                                                const glm::vec3& edge2Start, const glm::vec3& edge2End);
};

