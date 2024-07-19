#include "StaticObject.h"

StaticObject::StaticObject() : PhysicsObject() {
        this->assetType = Type::StaticObject;
}

StaticObject::StaticObject(std::string UID, std::string modelFilePath, glm::vec3 position, Shape::Type boundingVolume) : 
        PhysicsObject(UID, position, modelFilePath, boundingVolume) {}

void StaticObject::integrate(float duration) {
        return;
}

void StaticObject::update(float duration) {
        return;
}