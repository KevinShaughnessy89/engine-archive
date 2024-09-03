#include "PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "GravityForceGenerator.h"
#include "ProjectileForceGenerator.hpp"
#include "/home/kevinshaughnessy89/engine/src/rendering/CameraManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/collision/CollisionShape.h"
#include "StaticObject.h"
#include "DynamicObject.h"

void PhysicsManager::applyGravity() {
    for (auto& object : DynamicObjectRegistry) {
            ObjectForceRegistry.applyForceOnObject(object, &Gravity);
        }
    }

void PhysicsManager::applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force, DynamicObject* object) {
    ProjectileForceGenerator* pf = new ProjectileForceGenerator(position, direction, force);
        ObjectForceRegistry.applyForceOnObject(object, pf);
}

void PhysicsManager::printObjectLibrary() {
    for (auto i = DynamicObjectRegistry.begin(); i != DynamicObjectRegistry.end(); i++) {
        std::cout << "PhysicsManager object library, object: " << (*i)->UID << std::endl;
    }
}

void PhysicsManager::addDynamicObject(DynamicObject* object) {
    DynamicObjectRegistry.push_back(object);
}

void PhysicsManager::addStaticObject(StaticObject* object) {
    StaticObjectRegistry.push_back(object);
}


void PhysicsManager::integrateGlobal(float duration) {
    for (auto& object : DynamicObjectRegistry) {
            object->update(duration);
    }   
}

glm::mat3 PhysicsManager::calculateInverseTranspose(glm::mat4 modelMatrix) {
    glm::mat3 mat3Model = glm::mat3(modelMatrix);

    float determinant = glm::determinant(mat3Model);

    if (std::abs(determinant) < 1e-6) {
        std::cerr << "Error: Determinant is zero, matrix is not invertible! (calculateInverseTranspose() on object " << std::endl;
        glm::mat3 identityMatrix = glm::mat3(1.0f);
        return identityMatrix;
    }

    glm::mat3 inverseMat = glm::inverse(mat3Model);
    glm::mat3 inverseTranspose = glm::transpose(inverseMat);
    return inverseTranspose;
}

void PhysicsManager::drawObjects(ShaderProgram* shader) {
    shader->use();
    for (auto& object : DynamicObjectRegistry) {
        if (object->objectModel == NULL) return;
        shader->setMat4("model", object->modelMatrix);
        shader->setMat3("inverseTranspose", calculateInverseTranspose(object->modelMatrix));
        object->objectModel->Draw(*shader, AssetType::Mesh);
        object->narrowBoundingVolume->render(shader, AssetType::Mesh);
    }
    for (auto& object : StaticObjectRegistry) {
        if (object->objectModel == NULL) return;
        shader->setMat4("model", object->modelMatrix);
        shader->setMat3("inverseTranspose", calculateInverseTranspose(object->modelMatrix));
        object->objectModel->Draw(*shader, AssetType::Mesh);
    }
}

void PhysicsManager::applyForceOnObject( DynamicObject* object, ObjectForceGenerator* fg ) {
    ObjectForceRegistry.applyForceOnObject(object,fg);
}

void PhysicsManager::runPhysics(float duration) {
    applyGravity();
    ObjectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

