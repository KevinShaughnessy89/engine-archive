#include "PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/collision/AABB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"

PhysicsObject::PhysicsObject() {
    UID = "null";
    position = glm::vec3(0.0f, 0.0f, 0.0f);
    angularPosition = glm::vec3(0.0f, 0.0f, 0.0f);
    translationMatrix = glm::mat4(1.0f);
    rotationMatrix = glm::mat3(1.0f);
    modelMatrix = glm::mat4(1.0f);
    boundingVolume = nullptr;
    Shape::Type volumeType;
    objectModel = nullptr;
    principleAxes = glm::mat3(1.0f);
    centroid = glm::vec3(0.0f, 0.0f, 0.0f);
    restitution = 1.0f;
    friction = 1.0f;
    isAwake = false;
    forceApplied = false;
    sleepTimer = 0.0f;
}
/*(const glm::vec3& position, const glm::vec3& normal) { // set up orientated plane
    glm::vec3 tangent1 = glm::normalize(glm::cross(normal, glm::vec3(0.0f, 0.0f, 1.0f)));
    if (glm::length(tangent1) < 0.001f) {
        tangent1 = glm::normalize(glm::cross(normal, glm::vec3(0.0f, 1.0f, 0.0f)));
    }
    glm::vec3 tangent2 = glm::normalize(glm::cross(normal, tangent1));
    
    setBoundingVolume(new Plane(
        position,
        position + tangent1,
        position + tangent2
    ));
}*/
PhysicsObject::PhysicsObject(std::string UID, glm::vec3 position, std::string modelFilePath, Shape::Type bv)
: PhysicsObject() {
    this->UID = UID;
    this->position = position;
    if ( modelFilePath.compare("null") == 0) {
        objectModel = nullptr;
    } else {
        objectModel = new Model(modelFilePath);
        switch (bv) {
            case Shape::Type::AABB:
                setBoundingVolume(new AABB(*this));
                this->volumeType = Shape::Type::AABB;
                break;
            case Shape::Type::Plane:
                setBoundingVolume(new Plane(
                        glm::vec3(position.x, 0.0f, position.z),          // Point on the plane
                        glm::vec3(position.x + 1.0f, 0.0f, position.z),   // Another point on the X-axis
                        glm::vec3(position.x, 0.0f, position.z + 1.0f)    // A third point towards the Z-axis
                    ));
                this->volumeType = Shape::Type::Plane;
       }
    setInitialPosition(position); // set to initial position
    updateModelMatrix();
    boundingVolume->update(*this); // update after model matrix is properly initialized
    }
}

void PhysicsObject::translate(glm::vec3 translation) {
    this->position += translation;
    centroid += translation;
    this->translationMatrix = glm::translate(this->translationMatrix, translation);
    std::cout << "centroid after translation: " << glm::to_string(centroid) << std::endl;
}

void PhysicsObject::rotate(glm::vec3 rotationAngle) {
    if (glm::length(rotationAngle) < Config::EPSILON) {
        return;
    }
    glm::mat3 deltaRotation = glm::mat3(glm::rotate(glm::mat4(1.0f), glm::length(rotationAngle), glm::normalize(rotationAngle)));
    this->rotationMatrix = this->rotationMatrix * deltaRotation;
    rotationMatrix[0] = glm::normalize(glm::vec3(rotationMatrix[0]));
    rotationMatrix[1] = glm::normalize(glm::vec3(rotationMatrix[1]));
    this->rotationMatrix[2] = glm::cross(this->rotationMatrix[0], this->rotationMatrix[1]);
    this->rotationMatrix[1] = glm::cross(glm::vec3(rotationMatrix[2]), glm::vec3(rotationMatrix[0]));
    this->angularPosition += rotationAngle;
}

void PhysicsObject::setInitialPosition(glm::vec3 position) {
    translationMatrix = glm::translate(translationMatrix, position);
}

void PhysicsObject::setPositionXYZ(int axis, float value) {
    glm::vec3 deltaPosition = this->position;
    if (axis == 0) this->position.x = value;
    if (axis == 1) this->position.y = value;
    if (axis == 2) this->position.z = value;
    deltaPosition = position - deltaPosition;
    translationMatrix = glm::translate(translationMatrix, deltaPosition);
}


void PhysicsObject::updateModelMatrix() {
    modelMatrix[0][0] = rotationMatrix[0][0]; 
    modelMatrix[0][1] = rotationMatrix[0][1];
    modelMatrix[0][2] = rotationMatrix[0][2];
    modelMatrix[1][0] = rotationMatrix[1][0];
    modelMatrix[1][1] = rotationMatrix[1][1];
    modelMatrix[1][2] = rotationMatrix[1][2];
    modelMatrix[2][0] = rotationMatrix[2][0];
    modelMatrix[2][1] = rotationMatrix[2][1];
    modelMatrix[2][2] = rotationMatrix[2][2];

    modelMatrix[3][0] = translationMatrix[3][0];  
    modelMatrix[3][1] = translationMatrix[3][1];
    modelMatrix[3][2] = translationMatrix[3][2];
    modelMatrix[3][3] = 1.0f;  

    modelMatrix[0][3] = 0.0f;
    modelMatrix[1][3] = 0.0f; 
    modelMatrix[2][3] = 0.0f;
}

void PhysicsObject::createRotationMatrix(const glm::mat3& principleAxes) {
    // Convert mat3 to mat4, adding the fourth row and column for homogeneous coordinates
    this->rotationMatrix = glm::mat4(
        principleAxes[0][0], principleAxes[0][1], principleAxes[0][2], 0.0f,
        principleAxes[1][0], principleAxes[1][1], principleAxes[1][2], 0.0f,
        principleAxes[2][0], principleAxes[2][1], principleAxes[2][2], 0.0f,
        0.0f,               0.0f,               0.0f,               1.0f
    );
}
