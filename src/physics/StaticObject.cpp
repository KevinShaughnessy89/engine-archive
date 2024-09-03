#include "StaticObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionShape.h"

StaticObject::StaticObject() : PhysicsObject() {
        this->assetType = ObjectType::StaticObject;
}

StaticObject::StaticObject(std::string UID, std::string modelFilePath, glm::vec3 position, VolumeType narrowBoundingVolume) : 
        PhysicsObject(UID, position, modelFilePath, narrowBoundingVolume) {}

void StaticObject::integrate(float duration) {
        return;
}

void StaticObject::update(float duration) {
        return;
}