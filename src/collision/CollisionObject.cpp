#include "core/PrecompiledHeader.hpp"
#include "CollisionObject.hpp"

#include "collision/CollisionManager.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/GeometricData.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/Sphere.hpp"
#include "environment/Triangle.hpp"
#include "rendering/Model.hpp"

CollisionObject::CollisionObject() {
    this->boundingVolume = nullptr;
}

CollisionObject::CollisionObject(CollisionType collisionType, std::shared_ptr<CollisionShape> boundingVolume) : collisionType(collisionType), boundingVolume(boundingVolume) {
    
}

CollisionObject::CollisionObject(CollisionType collisionType) : collisionType(collisionType) {
    switch (collisionType) {
        case CollisionType::ConvexHull:
            this->boundingVolume = std::make_shared<ConvexHull>();
            break;
        case CollisionType::OBB:
            this->boundingVolume = std::make_shared<OBB>();
            break;
        case CollisionType::AABB:
            this->boundingVolume = std::make_shared<AABB>();
            break;
        case CollisionType::Sphere:
            this->boundingVolume = std::make_shared<Sphere>();
            break;
        case CollisionType::Plane:
            this->boundingVolume = std::make_shared<Plane>();
            break;
        case CollisionType::Triangle:
            this->boundingVolume = std::make_shared<Triangle>();
            break;
        default:
            // std::cout << "invalid bounding volume type" << std::endl;
            break;
    }
}

void CollisionObject::initCollisionObject(GeometricData geoData) {
    boundingVolume->defineBoundingVolume(geoData);
}

void CollisionObject::updateCollisionObject(Model* model) {
    if (model != nullptr) {
        boundingVolume->update(model);
    }
}

void CollisionObject::translateBoundingVolumes(const glm::vec3& translation) {
    boundingVolume->previousCenter = boundingVolume->currentCenter;
    boundingVolume->currentCenter += translation;
}

CollisionShape* CollisionObject::getShape(CollisionLevel level) {
    return boundingVolume;
}
