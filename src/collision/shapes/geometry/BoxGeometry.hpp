#pragma once

#include "collision/shapes/geometry/GeometryObject.hpp"
#include "core/PrecompiledHeader.hpp"

class Model;
class PhysicsObject;
class OBB;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

class BoxGeometry : public GeometryObject {
   public:
    BoxGeometry();

    // Helper function to project OBB onto an axis
    static void projectOBBOntoAxis(const OBB* obb, const glm::vec3& axis, float& min,
                                   float& max) const;

    // Helper function to project triangle onto an axis
    static void projectTriangleOntoAxis(const glm::vec3& v0, const glm::vec3& v1,
                                        const glm::vec3& v2, const glm::vec3& axis, float& min,
                                        float& max) const;

    static bool projectionsOverlap(float min1, float max1, float min2, float max2,
                                   float& overlap) const;

    // Get the closest point on OBB to a given point
    static glm::vec3 getClosestPointOnOBB(const OBB* obb, const glm::vec3& point) const;

    // Check if a point is inside the OBB
    static bool isPointInside(const OBB* obb, const glm::vec3& point) const;

    // Get the penetration depth and normal for a point inside the OBB
    static void getPointPenetration(const OBB* obb, const glm::vec3& point, glm::vec3& normal,
                                    float& penetration) const;

    // Clip triangle edge against OBB face
    static void clipEdgeAgainstFace(const glm::vec3& v0, const glm::vec3& v1,
                                    const glm::vec3& faceNormal, float faceDistance,
                                    std::vector<glm::vec3>& clippedPoints) const;

    static const std::vector<std::pair<int, int>> edgeIndices;
    static std::vector<EdgeSet> oppositeFaceIndices;
};
