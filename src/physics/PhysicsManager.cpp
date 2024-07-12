#include "PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "PhysicsObject.h"

void PhysicsManager::applyGravity() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if ((*i)->assetType == PhysicsObject::Type::DynamicObject) {
            DynamicObject* dynamicObject = static_cast<DynamicObject*>((*i));
            ObjectForceRegistry.applyForceOnObject(dynamicObject, &Gravity);
        }
    }
}

void PhysicsManager::applyProjectileForce(glm::vec3 position, glm::vec3 direction, float force, PhysicsObject* physicsObject) {
    ProjectileForceGenerator* pf = new ProjectileForceGenerator(position, direction, force);
    if (physicsObject->assetType == PhysicsObject::Type::DynamicObject) {
        DynamicObject* dynamicObject = static_cast<DynamicObject*>((physicsObject));
        ObjectForceRegistry.applyForceOnObject(dynamicObject, pf);
    }
}

void PhysicsManager::printObjectLibrary() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "PhysicsManager object library, object: " << (*i)->UID << std::endl;
    }
}

void PhysicsManager::addObject(PhysicsObject* object) {
    ObjectRegistry.push_back(object);
}

void PhysicsManager::integrateGlobal(float duration) {
    std::cout << "in intergrateGlobal" << std::endl;
    printObjectLibrary();
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if ((*i)->assetType == PhysicsObject::Type::DynamicObject) {
            DynamicObject* dynamicObject = static_cast<DynamicObject*>(*i);
            (dynamicObject)->printMemberVariables();
            (dynamicObject)->integrate(duration);
        }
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
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "in drawObjects() for " << (*i)->UID << std::endl;
        if ((*i)->objectModel == NULL) return;
        shader->setMat4("model", (*i)->modelMatrix);
        std::cout << "drawing: " << (*i)->UID << "with model matrix: " << glm::to_string((*i)->modelMatrix) << std::endl;
        shader->setMat3("inverseTranspose", calculateInverseTranspose((*i)->modelMatrix));
        (*i)->objectModel->Draw(*shader, AssetType::Mesh);
    }
}

void PhysicsManager::applyForceOnObject( DynamicObject* physicsObject, ObjectForceGenerator* fg ) {
    ObjectForceRegistry.applyForceOnObject(physicsObject,fg);
}

void PhysicsManager::runPhysics(float duration) {

    // need to check if collision or not, if yes then resolve() if no then integrate().
    // resolve() should update the modelMatrix accordingly but both can't run in the 
    // same frame. Right now resolve() isn't having any affect on the model matrix.
    //applyGravity();
    ObjectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

