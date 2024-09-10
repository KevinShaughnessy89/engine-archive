#include "CollisionObject.h"
#include "collision/shapes/CollisionShape.h"
#include "collision/shapes/CollisionAABB.h"
#include "collision/shapes/OBB.h"
#include "collision/shapes/Sphere.h"
#include "collision/shapes/TerrainTriangle.h"
#include "collision/CollisionManager.hpp"
#include "rendering/Model.h"

CollisionObject::CollisionObject(CollisionType collisionType) : collisionType(collisionType) {
    switch (collisionType) {
        case CollisionType::ConvexHull:
            this->boundingVolume = new ConvexHull();
            break;
        case CollisionType::OBB:
            this->boundingVolume = new OBB();
            break;
        case CollisionType::AABB:
            this->boundingVolume = new CollisionAABB();
            break;
        case CollisionType::Sphere:
            this->boundingVolume = new Sphere();
            break;
        case CollisionType::Plane:
            this->boundingVolume = new Plane();
            break;
        default:
            std::cout << "invalid bounding volume type" << std::endl;
    }

}

void CollisionObject::initCollisionObject(Model* objectModel) {
    boundingVolume->defineBoundingVolume(objectModel);
    boundingSphere->defineBoundingVolume(objectModel);
    boundingBox->defineBoundingVolume(objectModel);
    partitionVolume->defineBoundingVolume(objectModel);
}

void CollisionObject::updateCollisionObject(PhysicsObject& obj) {
    boundingVolume->update(obj);
    boundingSphere->update(obj);
    boundingBox->update(obj);
    partitionVolume->update(obj);
}