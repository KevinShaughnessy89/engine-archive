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
#include "environment/TerrainTriangle.hpp"
#include "rendering/Model.hpp"

CollisionObject::CollisionObject() {
    this->boundingVolume = nullptr;
    this->boundingBox = new OBB();
    this->boundingSphere = new Sphere();
    this->partitionVolume = new AABB();
}

CollisionObject::CollisionObject(CollisionType collisionType) : collisionType(collisionType) {
    this->boundingSphere = new Sphere();
    this->boundingBox = new OBB();
    this->partitionVolume = new AABB();

    switch (collisionType) {
        case CollisionType::ConvexHull:
            this->boundingVolume = new ConvexHull();
            break;
        case CollisionType::OBB:
            this->boundingVolume = boundingBox;
            break;
        case CollisionType::AABB:
            this->boundingVolume = new AABB();
            break;
        case CollisionType::Sphere:
            this->boundingVolume = boundingSphere;
            break;
        case CollisionType::Plane:
            this->boundingVolume = new Plane();
            break;
        case CollisionType::Triangle:
            this->boundingVolume = new Triangle();
            break;
        default:
            // std::cout << "invalid bounding volume type" << std::endl;
            break;
    }
}

void CollisionObject::initCollisionObject(GeometricData geoData) {
    boundingVolume->defineBoundingVolume(geoData);
    boundingSphere->defineBoundingVolume(geoData);
    boundingBox->defineBoundingVolume(geoData);
    partitionVolume->defineBoundingVolume(geoData);
}

void CollisionObject::updateCollisionObject(Model* model) {
    if (model != nullptr) {
        boundingVolume->update(model);
        boundingSphere->update(model);
        boundingBox->update(model);
        partitionVolume->update(model);
    }
}

void CollisionObject::translateBoundingVolumes(const glm::vec3& translation) {
    boundingVolume->previousCenter = boundingVolume->currentCenter;
    boundingSphere->previousCenter = boundingSphere->currentCenter;
    boundingBox->previousCenter = boundingBox->currentCenter;
    partitionVolume->previousCenter = partitionVolume->currentCenter;
    boundingVolume->currentCenter += translation;
    boundingSphere->currentCenter += translation;
    boundingBox->currentCenter += translation;
    partitionVolume->currentCenter += translation;
}

CollisionShape* CollisionObject::getShape(CollisionLevel level) {
    if (level == CollisionLevel::ONE) return boundingSphere;
    if (level == CollisionLevel::TWO) return boundingBox;
    if (level == CollisionLevel::THREE) return boundingVolume;
}
