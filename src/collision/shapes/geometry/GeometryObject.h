#pragma once

class GeometryObject {

    public:
        glm::vec3 closestPointOnLine(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd);

};