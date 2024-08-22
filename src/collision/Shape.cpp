#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"

glm::vec3 Shape::closestPointOnLine(const glm::vec3& point, const glm::vec3& lineStart, const glm::vec3& lineEnd) {
    glm::vec3 line = lineEnd - lineStart;
    float t = glm::dot(point - lineStart, line) / glm::dot(line, line);
    t = glm::clamp(t, 0.0f, 1.0f);
    return lineStart + t * line;
}


VolumeType Shape::createType(const std::string& typeStr) {
    if (typeStr == "ConvexHull") return VolumeType::ConvexHull;
    if (typeStr == "OBB") return VolumeType::OBB;
    if (typeStr == "Sphere") return VolumeType::Sphere;
    if (typeStr == "Plane") return VolumeType::Plane;
    // Add other types as needed
    
    throw std::invalid_argument("Unknown type: " + typeStr);
}

std::string Shape::toString(const VolumeType type) {
    switch (type) {
        case VolumeType::ConvexHull: return "ConvexHull";
        case VolumeType::Plane: return "Plane";
        case VolumeType::OBB: return "OBB";
        default: return "Unknown";
    }
}