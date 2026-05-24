#pragma once
#include "core/PrecompiledHeader.hpp"

#include "BoxGeometry.hpp"

class AABB;

class AABBGeometry: public BoxGeometry {
    public:

        AABBGeometry() {}
        static void projectAABBOntoAxis(const AABB* aabb, const glm::vec3& axis, float& min, float& max);
        static std::array<glm::vec3, 8> getAABBCorners(const AABB* aabb);
        static bool containsPoint(const AABB* aabb, const glm::vec3& point);
};
