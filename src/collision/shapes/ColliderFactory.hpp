#pragma once

#include "core/PrecompiledHeader.hpp"
#include "components/collision/ShapeData.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "collision/CollisionType.hpp"

class ColliderFactory {
    public:
    static OBBData& addOBB(entt::registry& reg, entt::entity e) {
        return reg.emplace<OBBData>(e);
    }

    static SphereData& addSphere(entt::registry& reg, entt::entity e) {
        return reg.emplace<SphereData>(e);
    }

    static TriangleData& addTriangle(entt::registry& reg, entt::entity e) {
        return reg.emplace<TriangleData>(e);
    }

    static CollisionType fromString(const std::string& typeStr) {
        if (typeStr == "ConvexHull") return CollisionType::ConvexHull;
        if (typeStr == "OBB") return CollisionType::OBB;
        if (typeStr == "Sphere") return CollisionType::Sphere;
        if (typeStr == "Plane") return CollisionType::Plane;

        return CollisionType::OBB;

        throw std::invalid_argument("Unknown type: " + typeStr);
}

};