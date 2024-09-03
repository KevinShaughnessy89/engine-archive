#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"

VolumeType CollisionShape::createType(const std::string& typeStr) {
    if (typeStr == "ConvexHull") return VolumeType::ConvexHull;
    if (typeStr == "OBB") return VolumeType::OBB;
    if (typeStr == "Sphere") return VolumeType::Sphere;
    if (typeStr == "Plane") return VolumeType::Plane;
    // Add other types as needed
    
    throw std::invalid_argument("Unknown type: " + typeStr);
}

std::string CollisionShape::toString(const VolumeType type) {
    switch (type) {
        case VolumeType::ConvexHull: return "ConvexHull";
        case VolumeType::Plane: return "Plane";
        case VolumeType::OBB: return "OBB";
        default: return "Unknown";
    }
}