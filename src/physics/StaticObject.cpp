#include "core/PrecompiledHeader.hpp"
#include "StaticObject.hpp"
#include "collision/shapes/CollisionShape.hpp"

StaticObject::StaticObject() : PhysicsObject() {
}

StaticObject::StaticObject(std::string UID, Model* model, glm::vec3 position, CollisionType boundingVolume) : 
        PhysicsObject(UID, position, model, boundingVolume) {}

void StaticObject::integrate(float duration) {
        return;
}

void StaticObject::update(float duration) {
        return;
}
