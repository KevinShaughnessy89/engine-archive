#include "PhysicsObject.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Model.h"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ConvexHull.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Shape.h"


PhysicsObject::PhysicsObject() {
    UID = "null";
    position = glm::vec3(0.0f, 0.0f, 0.0f);
    angularPosition = glm::vec3(0.0f, 0.0f, 0.0f);
    translationMatrix = glm::mat4(1.0f);
    rotationMatrix = glm::mat3(1.0f);
    modelMatrix = glm::mat4(1.0f);
    narrowBoundingVolume = nullptr;
    objectModel = nullptr;
    principleAxes = glm::mat3(1.0f);
    centroid = glm::vec3(0.0f, 0.0f, 0.0f);
    restitution = 1.0f;
    friction = 1.0f;
    isAwake = true;
    forceApplied = false;
    sleepTimer = 0.0f;
}

PhysicsObject::PhysicsObject(std::string UID, glm::vec3 position, std::string modelFilePath, VolumeType narrowBoundingVolume)
: PhysicsObject() {
    this->UID = UID;
    this->position = position;
    if ( modelFilePath.compare("null") == 0) {
        objectModel = nullptr;
    } else {
        objectModel = new Model(modelFilePath);
        switch (narrowBoundingVolume) {
            case VolumeType::ConvexHull:
                setNarrowBoundingVolume(new ConvexHull(*this));
                break;
            case VolumeType::OBB:
                setNarrowBoundingVolume(new OBB(*this));
                break;
            case VolumeType::Plane:
                setNarrowBoundingVolume(new Plane(
                        glm::vec3(position.x, 0.0f, position.z),          // Point on the plane
                        glm::vec3(position.x + 1.0f, 0.0f, position.z),   // Another point on the X-axis
                        glm::vec3(position.x, 0.0f, position.z + 1.0f)    // A third point towards the Z-axis
                    ));
            default:
                std::cout << "invalid volume type" << std::endl;
       }
    setBroadBoundingVolume();
    this->narrowVolumeType = narrowBoundingVolume;
    this->broadVolumeType = BROAD_PHASE_BV;
    setInitialPosition(position); // set to initial position
    updateModelMatrix();
    }
}

void PhysicsObject::translate(glm::vec3 translation) {
    this->position += translation;
    centroid += translation;
    this->translationMatrix = glm::translate(this->translationMatrix, translation);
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

    broadBoundingVolume->update(this);
    narrowBoundingVolume->update(this);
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

void PhysicsObject::setNarrowBoundingVolume(Shape* shape) {
    narrowBoundingVolume = shape;
}

Shape* PhysicsObject::getNarrowBoundingVolume() const {
    return narrowBoundingVolume;
}

void PhysicsObject::setBroadBoundingVolume() {
    broadBoundingVolume = new OBB(*this);
    std::cout << "set broad BV" << std::endl;
}

Shape* PhysicsObject::getBroadBoundingVolume() {
    return broadBoundingVolume;
}