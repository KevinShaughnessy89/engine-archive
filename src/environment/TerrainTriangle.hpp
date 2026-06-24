#pragma once

#include "collision/CollisionType.hpp"
class TerrainTriangle : public StaticObject {

    public:
        TerrainTriangle(glm::vec3 v1, glm::vec3 v2, glm::vec3 v3) : StaticObject(CollisionType::TerrainTriangle, new Triangle(v1, v2, v3)) {}
        ~TerrainTriangle() = default;
};