#include "PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ObjectContact.h"
#include "Object.h"

void PhysicsManager::applyGravity() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        if (i->staticFlag == 0) {
            ObjectForceRegistry.applyForceOnObject(*i, Gravity);
        }
    }
}

void PhysicsManager::applyProjectileForce(glm::vec3 position, Object* object) {
    ProjectileForceGenerator* hit = new ProjectileForceGenerator(position);
    ObjectForceRegistry.applyForceOnObject(*object, *hit);
}

void PhysicsManager::printObjectLibrary() {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "PhysicsManager object library, object: " << i->UID << std::endl;
    }
}

// adds pointer without transfering ownership
void PhysicsManager::addObject(Object object) {
    ObjectRegistry.push_back(object);
}

void PhysicsManager::integrateGlobal(float duration) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        i->integrate(duration);
    }   
}

void PhysicsManager::drawObjects(ShaderProgram* shader) {
    for (auto i = ObjectRegistry.begin(); i != ObjectRegistry.end(); i++) {
        std::cout << "in PhysicsManager drawing: " << i->UID << std::endl;
        i->Draw(*shader);
        //verifyMaterialUniform(shader);
    }
}


void PhysicsManager::verifyMaterialUniform(ShaderProgram* shader) {
  GLuint materialDiffuseLoc = glGetUniformLocation(shader->ID, "material.diffuse");
  GLuint materialSpecularLoc = glGetUniformLocation(shader->ID, "material.specular");
  GLuint materialShininessLoc = glGetUniformLocation(shader->ID, "material.shininess");

  if (materialDiffuseLoc == -1) {
    std::cout << "Error: Uniform 'material.diffuse' not found in shader program." << std::endl;
  }

  else if (materialSpecularLoc == -1) {
      std::cout << "Error: Uniform 'material.specular' not found in shader program." << std::endl;
  }

  else if (materialShininessLoc == -1) {
      std::cout << "Error: Uniform 'material.shininess' not found in shader program." << std::endl;
  } else std::cout << "material uniforms verified" << std::endl;

  float shininessValue;
  glGetUniformfv(shader->ID, materialShininessLoc, &shininessValue);
  std::cout << "Shininess Value: " << shininessValue << std::endl;
}

void PhysicsManager::applyForceOnObject( Object &obj, ObjectForceGenerator &fg ) {
    ObjectForceRegistry.applyForceOnObject(obj,fg);
}

void PhysicsManager::runPhysics(float duration) {

    // need to check if collision or not, if yes then resolve() if no then integrate().
    // resolve() should update the modelMatrix accordingly but both can't run in the 
    // same frame. Right now resolve() isn't having any affect on the model matrix.
    applyGravity();
    ObjectForceRegistry.updateForces(duration);
    integrateGlobal(duration);
}

