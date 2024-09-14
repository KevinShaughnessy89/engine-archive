#include "CollisionObject.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "collision/shapes/AABB.hpp"
#include "collision/shapes/OBB.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Plane.hpp"
#include "collision/shapes/ConvexHull.hpp"
#include "collision/shapes/TerrainTriangle.hpp"
#include "collision/CollisionManager.hpp"
#include "rendering/Model.hpp"

CollisionObject::CollisionObject() {
    this->boundingVolume = nullptr;
    this->boundingBox = new OBB();
    this->boundingSphere = new Sphere();
}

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
        case CollisionType::Plane:
            this->boundingVolume = new Plane();
            break;
        default:
            std::cout << "invalid bounding volume type" << std::endl;
    }
    this->boundingSphere = new Sphere();
    this->boundingBox = new OBB();
    this->partitionVolume = new AABB();
}

void CollisionObject::initCollisionObject(Model* objectModel) {
    if (objectModel != nullptr) {
        boundingVolume->defineBoundingVolume(objectModel);
        boundingSphere->defineBoundingVolume(objectModel);
        boundingBox->defineBoundingVolume(objectModel);
        partitionVolume->defineBoundingVolume(objectModel);
    }
}

void CollisionObject::updateCollisionObject(PhysicsObject* obj) {
    if (obj != nullptr) {
        boundingVolume->update(obj);
        boundingSphere->update(obj);
        boundingBox->update(obj);
        partitionVolume->update(obj);
    }
}

CollisionShape* CollisionObject::getShape(CollisionLevel level) {
    if (level == CollisionLevel::ONE) return boundingSphere;
    if (level == CollisionLevel::TWO) return boundingBox;
    if (level == CollisionLevel::THREE) return boundingVolume;
}
