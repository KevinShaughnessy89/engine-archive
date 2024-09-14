#pragma once

#include "collision/shapes/geometry/GeometryObject.hpp"

class Model;
class PhysicsObject;

using EdgeSet = std::pair<std::pair<int, int>, std::array<std::pair<int, int>, 2>>;

class BoxGeometry : public GeometryObject {
    public:
        BoxGeometry();

        static const std::vector<std::pair<int, int>> edgeIndices;
        static std::vector<EdgeSet> oppositeFaceIndices;
};