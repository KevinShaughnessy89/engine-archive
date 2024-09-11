#include "PlaneGeometry.hpp"
#include "rendering/Model.hpp"
#include "physics/PhysicsObject.hpp"


PlaneGeometry::PlaneGeometry(glm::vec3 pointA, glm::vec3 pointB, glm::vec3 pointC) {
    normal = glm::normalize(glm::cross( (pointC - pointA), (pointB - pointA)));
    offset = -glm::dot(normal, pointA);
    pointOnPlane = pointA;
}

bool PlaneGeometry::isPointOnPlane(const glm::vec3& point) {
    return (glm::dot(normal, point) < offset + Config::EPSILON &&
            glm::dot(normal,point) > offset - Config::EPSILON);
}