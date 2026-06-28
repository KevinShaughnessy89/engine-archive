#pragma once

#include "collision/CollisionType.hpp"
#include "collision/QuickHull/QuickHull.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"

struct TriangleData {
    static int triangleIndex;
    glm::vec3 vertices[3];
    int indices[3];
    glm::vec3 normal;
    float planeOffset = 0.f;
    glm::vec3 initialCenter;
    glm::vec3 currentCenter;
    glm::vec3 previousCenter;
    glm::vec3 min;
    glm::vec3 max;
};

struct SphereData {
    glm::vec3 initialCenter;
    glm::vec3 currentCenter;
    glm::vec3 previousCenter;
    glm::vec3 min;
    glm::vec3 max;
    glm::vec3 center;
    float radius;
};

struct OBBData {
    glm::vec3 initialCenter;
    glm::vec3 currentCenter;
    glm::vec3 previousCenter;
    glm::vec3 min;
    glm::vec3 max;
    std::vector<glm::vec3> initialCorners;
    std::vector<glm::vec3> currentCorners;
    std::array<glm::vec3, 3> initialAxes;
    std::array<glm::vec3, 3> currentAxes;
    glm::vec3 halfExtents;
};

struct PlaneData {
    glm::vec3 normal;
    float offset;
    glm::vec3 pointOnPlane;
    glm::vec3 min;
    glm::vec3 max;
};

struct AABBData {
    glm::vec3 initialCenter;
    glm::vec3 currentCenter;
    glm::vec3 previousCenter;
    glm::vec3 min;
    glm::vec3 max;
    glm::vec3 halfExtents;
};

struct RayData {
    glm::vec3 origin;
    glm::vec3 direction;
    glm::vec3 min;
    glm::vec3 max;
};

struct ConvexHullData {
    glm::vec3 initialCenter;
    glm::vec3 currentCenter;
    glm::vec3 previousCenter;
    glm::vec3 min;
    glm::vec3 max;
};

struct ShapeData {
    std::variant<TriangleData, SphereData, OBBData, PlaneData, AABBData, RayData, ConvexHullData>
        data;
    CollisionType type;
    entt::entity owner;
};

struct GeometricData {
    glm::vec3 min;
    glm::vec3 max;
    std::vector<quickhull::Vector3<float>> pointCloud;
};
