#pragma once
#include "core/PrecompiledHeader.hpp"

#include "BoxGeometry.hpp"

class OBB;

class OBBGeometry : public BoxGeometry {

    public:

        OBBGeometry() {}

        static std::vector<glm::vec3> getEdges(const OBB* obb);
        static void projectOBBOntoAxis(const OBB* obb, const glm::vec3& axis, float& max, float& min);
        static bool testAxisSeparation(const OBB* obb, const glm::vec3& axis, const std::vector<glm::vec3>& points);
        static std::vector<int> getFurthestVertices(const OBB* obb, const glm::vec3& point);
        static glm::vec3 calculateLocalCoordinates(const OBB* obb, const glm::vec3& P);
        static glm::vec3 getOppositeEdgeCenter(const OBB* obb, const glm::vec3& vertexA, const glm::vec3& vertexB, const glm::vec3& normal);
        static bool containsPoint(const OBB* obb, const glm::vec3& point);

};
