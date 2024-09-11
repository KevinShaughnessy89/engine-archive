#include "PhysicsManager.hpp"
#include "rendering/ShaderProgram.hpp"
#include "GravityForceGenerator.hpp"
#include "ProjectileForceGenerator.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/Model.hpp"
#include "PhysicsObject.hpp"
#include "collision/shapes/CollisionShape.hpp"
#include "StaticObject.hpp"
#include "DynamicObject.hpp"

void PhysicsManager::applyGravity() {
    for (auto& object : dynamicObjectRegistry) {
            objectForceRegistry.applyForceOnObject(object, &Gravity);
        }
    }

void PhysicsManager::applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force, DynamicObject* object) {
    ProjectileForceGenerator* pf = new ProjectileForceGenerator(position, direction, force);
        objectForceRegistry.applyForceOnObject(object, pf);
}

void PhysicsManager::printObjectLibrary() {
    for (auto i = dynamicObjectRegistry.begin(); i != dynamicObjectRegistry.end(); i++) {
        std::cout << "PhysicsManager object library, object: " << (*i)->UID << std::endl;
    }
}

void PhysicsManager::addDynamicObject(DynamicObject* object) {
    dynamicObjectRegistry.push_back(object);
}

void PhysicsManager::addStaticObject(StaticObject* object) {
    staticObjectRegistry.push_back(object);
}


void PhysicsManager::integrateGlobal(float duration) {
    for (auto& object : dynamicObjectRegistry) {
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
    for (auto& object : dynamicObjectRegistry) {
        if (object->objectModel == NULL) return;
        shader->setMat4("model", object->modelMatrix);
        shader->setMat3("inverseTranspose", calculateInverseTranspose(object->modelMatrix));
        object->objectModel->Draw();
    }
    for (auto& object : staticObjectRegistry) {
        if (object->objectModel == NULL) return;
        shader->setMat4("model", object->modelMatrix);
        shader->setMat3("inverseTranspose", calculateInverseTranspose(object->modelMatrix));
        object->objectModel->Draw();
    }
}

void PhysicsManager::applyForceOnObject( DynamicObject* object, ObjectForceGenerator* fg ) {
    objectForceRegistry.applyForceOnObject(object,fg);
}

void PhysicsManager::runPhysics(float duration) {
    applyGravity();
    objectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

