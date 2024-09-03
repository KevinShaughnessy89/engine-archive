#include "CollisionObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionShape.h"

CollisionObject::CollisionObject(CollisionType collisionType) : collisionType(collisionType) {
    switch (collisionType) {
        case CollisionType::ConvexHull:
            this->boundingVolume = new ConvexHull();
            break;
        case CollisionType::OBB:
            this->boundingVolume = new OBB();
            break;
        case CollisionType::AABB:
            this->boundingVolume = new AABB();
            break;
        case CollisionType::Sphere:
            this->boundingVolume = new Sphere();
            break;
        case CollisionType::TerrainTriangle:
            this->boundingVolume = new TerrainTriangle();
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