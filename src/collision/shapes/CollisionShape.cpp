#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/CollisionAABB.hpp"
#include "collision/ContactResolver.hpp"
#include "physics/PhysicsObject.hpp"
#include "rendering/ShaderProgram.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/contact/ContactDetails.hpp"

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