#include "PlaneGeometry.hpp"
#include "rendering/Model.hpp"
#include "physics/PhysicsObject.hpp"
#include "collision/shapes/Plane.hpp"

bool PlaneGeometry::isPointOnPlane(Plane* plane, const glm::vec3& point) {
    return (glm::dot(plane->normal, point) < plane->offset + Config::EPSILON &&
            glm::dot(plane->normal, point) > plane->offset - Config::EPSILON);
}