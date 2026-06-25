#pragma once

#include <cstddef>
#include "GeometricData.hpp"
#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/CollisionType.hpp"
#include "rendering/Model.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/Triangle.hpp"

class ColliderFactory {
    public:
        static std::unique_ptr<CollisionShape> createCollisionShape(CollisionType type, std::unique_ptr<Model> model) {
            
            std::unique_ptr<CollisionShape> boundingVolume = nullptr;

            switch (type) {
                case CollisionType::ConvexHull:
                    boundingVolume = std::make_unique<ConvexHull>();
                    break;
                case CollisionType::OBB:
                    boundingVolume = std::make_unique<OBB>();
                    break;
                case CollisionType::AABB:
                    boundingVolume = std::make_unique<AABB>();
                    break;
                case CollisionType::Sphere:
                    boundingVolume = std::make_unique<Sphere>();
                    break;
                case CollisionType::Plane:
                    boundingVolume = std::make_unique<Plane>();
                    break;
                case CollisionType::Triangle:
                    boundingVolume = std::make_unique<Triangle>();
                    break;
                default:
                    std::cout << "invalid bounding volume type" << std::endl;
                    return nullptr;
                    break;
            }

            GeometricData data = model->calculateGeometricData();
            boundingVolume->defineBoundingVolume(data);

            return boundingVolume;
        }

        static void updateCollisionObject(std::unique_ptr<CollisionShape> boundingVolume, Model* model) {
            if (model != nullptr) {
                boundingVolume->update(model);
            }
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