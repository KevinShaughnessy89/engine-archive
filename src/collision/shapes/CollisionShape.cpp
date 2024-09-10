#include "collision/shapes/OBB.h"
#include "collision/shapes/Plane.h"
#include "collision/shapes/Ray.h"
#include "collision/shapes/CollisionAABB.h"
#include "collision/ContactResolver.h"
#include "physics/PhysicsObject.h"
#include "rendering/ShaderProgram.h"
#include "collision/shapes/ConvexHull.h"
#include "collision/shapes/Triangle.h"
#include "collision/shapes/Sphere.h"
#include "collision/shapes/contact/ContactDetails.h"

CollisionType CollisionShape::createType(const std::string& typeStr) {
    if (typeStr == "ConvexHull") return CollisionType::ConvexHull;
    if (typeStr == "OBB") return CollisionType::OBB;
    if (typeStr == "Sphere") return CollisionType::Sphere;
    if (typeStr == "Plane") return CollisionType::Plane;
    // Add other types as needed
    
    throw std::invalid_argument("Unknown type: " + typeStr);
}

std::string CollisionShape::toString(const CollisionType type) {
    switch (type) {
        case CollisionType::ConvexHull: return "ConvexHull";
        case CollisionType::Plane: return "Plane";
        case CollisionType::OBB: return "OBB";
        case CollisionType::Sphere: return "Sphere";
        case CollisionType::Triangle: return "Triangle";
        case CollisionType::AABB: return "AABB";
        default: return "Unknown";
    }
}