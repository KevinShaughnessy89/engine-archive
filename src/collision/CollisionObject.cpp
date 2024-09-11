#include "CollisionObject.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/CollisionAABB.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/TerrainTriangle.hpp"
#include "collision/CollisionManager.hpp"
#include "rendering/Model.hpp"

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