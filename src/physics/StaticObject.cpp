#include "StaticObject.hpp"
#include "collision/shapes/CollisionShape.hpp"

StaticObject::StaticObject() : PhysicsObject() {
}

StaticObject::StaticObject(std::string UID, std::string modelFilePath, glm::vec3 position, CollisionType boundingVolume) : 
        PhysicsObject(UID, position, modelFilePath, boundingVolume) {}

void StaticObject::integrate(float duration) {
        return;
}

void StaticObject::update(float duration) {
        return;
}