#pragma once

#include "collision/shapes/geometry/GeometryObject.hpp"
#include "core/PrecompiledHeader.hpp"

class Model;
class PhysicsObject;
class Ray;
class Triangle;

class TriangleGeometry : public GeometryObject {
   public:
    TriangleGeometry() {}
    static void calculateTriangleMinMax(Triangle* triangle);
    static void calculateNormal(Triangle* triangle);
    static float getDistanceAlongNormal(const Triangle* triangle, const Ray* ray);
    static glm::vec3 findClosestPointOnTriangle(const Triangle* triangle, const glm::vec3& point);
    static glm::vec3 closestPointOnEdge(const Triangle* triangle, glm::vec3 point, int edge);
    static bool isPointOnTriangleFace(const Triangle* triangle, const glm::vec3& point);
    static bool isPointOnTriangleEdge(const Triangle* triangle, const glm::vec3& point);
    static bool isPointInTriangle(const Triangle* triangle, const glm::vec3& point);
    static bool isPointInTriangleBarycentric(const Triangle* triangle,
                                             const glm::vec3& barycentric);
    static bool checkVertexIntersection(const Ray* ray, const glm::vec3& vertex, float epsilon);
    static bool checkEdgeIntersection(const Ray* ray, const glm::vec3& v1, const glm::vec3& v2,
                                      float epsilon);
    static glm::vec3 worldToBarycentric(const Triangle* triangle, const glm::vec3& worldPoint);
    static glm::vec3 barycentricToWorld(const Triangle* triangle, const glm::vec3& barycentric);
    glm::vec3 getBarycentricCoordinates(const Triangle* triangle, const glm::vec3& cameraPosition);
    static float getBarycentricHeightFromWorld(const Triangle* triangle,
                                               const glm::vec3& worldPoint);
};