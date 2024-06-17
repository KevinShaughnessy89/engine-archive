#include "Object.h"
#include <unordered_set>

Object::Object() {
    this->UID = "null";
    this->inverseMass = 1.0f;
    this->position = glm::vec3(0.0f, 0.0f, 0.0f);
    this->velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    this->acceleration = glm::vec3(0.0f, 0.0f, 0.0f);
    this->forceAcc = glm::vec3(0.0f, 0.0f, 0.0f);
    this->staticFlag = 1;
    this->objectModel = NULL;
    this->linearDamping = 0.75f;
    this->modelMatrix = glm::mat4(1.0f);
}

Object::Object(std::string UID, std::string modelFilePath, int staticFlag, float xInitial, float yInitial, float zInitial) :
    Object() {
    this->UID = UID;
    this->staticFlag = staticFlag;
    if (staticFlag == 1) {
        this->inverseMass = 0.0f;
    } else inverseMass = 1.0f;
    position = glm::vec3(xInitial,yInitial,zInitial);
    if ( modelFilePath.compare("null") == 0) {
        objectModel = NULL;
    } else {
        objectModel = new Model(modelFilePath);
        setAABB();
    }
    modelMatrix = glm::translate(modelMatrix, position); // set to initial position
}

Object::Object(std::string UID, std::string modelFilePath) : Object() { // helpful for creating objects that are instantiated later
    this->UID = UID;
    if ( modelFilePath.compare("null") == 0) {
        objectModel = NULL;
    } else {
        objectModel = new Model(modelFilePath);
        setAABB();
    }
}


Object::Object(const Object& other)
    : UID(other.UID),
      inverseMass(other.inverseMass),
      position(other.position),
      velocity(other.velocity),
      acceleration(other.acceleration),
      forceAcc(other.forceAcc),
      staticFlag(other.staticFlag),
      linearDamping(other.linearDamping),
      modelMatrix(other.modelMatrix),
      objectModel(other.objectModel),
      aabb(other.aabb) {
    // if (other.objectModel) {
    //     this->objectModel = new Model(*other.objectModel); // Assuming Model has a proper copy constructor
    // } else {
    //     this->objectModel = nullptr;
    // }
}

void Object::setAABB() {
    // this function creates memory leaks
    if (objectModel != NULL) {
        float* max = objectModel->getMaxCoordinates();
        float* min = objectModel->getMinCoordinates();
        for (int i = 0; i < 3; i++) {
            this->aabb.max[i] = max[i];
            this->aabb.min[i] = min[i];
        }
        // Calculate the range for each axis
        float rangeX = (max[0] - min[0]);
        float rangeY = (max[1] - min[1]);
        float rangeZ = (max[2] - min[2]);

        // Calculate the center using the actual range
        glm::vec3 center = glm::vec3(
            (max[0] + min[0]) / 2.0f,
            (max[1] + min[1]) / 2.0f,
            (max[2] + min[2]) / 2.0f
        );

        // Calculate half-width extents using the range
        float r[] = { rangeX / 2.0f, rangeY / 2.0f, rangeZ / 2.0f };
        center += position;
        aabb.center = center;
        for (int i = 0; i < 3; ++i) {
            aabb.r[i] = r[i];
        }
    }
}

void Object::linearMove(glm::vec3 target) {
    modelMatrix = glm::translate(modelMatrix, target);
}

void Object::rotate(float degrees, glm::vec3 axis) {
    modelMatrix = glm::rotate(modelMatrix, glm::radians(degrees), axis);
}

std::unordered_set<std:: string> outputHistoryObj_;
void Object::integrate(float duration) {
    // Calculate linear acceleration from force inputs.

    if (inverseMass == 0) return;
    
    glm::vec3 lastFrameAcceleration = acceleration;
    lastFrameAcceleration += forceAcc * inverseMass;

    // Adjust velocities.
    // Update linear velocity from both acceleration and impulse.
    velocity += lastFrameAcceleration * duration;
    
    // Impose drag.
    velocity *= pow(linearDamping, duration);
    
    // Adjust positions.
    // Update linear position.
    glm::vec3 deltaPosition = velocity * duration;
    // std::string output = "position of " + UID + ": " + glm::to_string(position) + "\nvelocity of " + 
    // UID + ": " + glm::to_string(velocity) + "\nforceAcc: " + glm::to_string(forceAcc) + "\nduration: " + std::to_string(duration) + "\n";
    // if (outputHistoryObj_.count(output) == 0 && staticFlag == 0) {
    //     std:: cout << output << std:: endl;
    //     outputHistoryObj_.insert(output);
    // }
    modelMatrix = glm::translate(modelMatrix, deltaPosition);
    position += deltaPosition;
    aabb.center += deltaPosition;

    forceAcc = glm::vec3(0.0f);
}

void Object::updateAABB(glm::vec3 delta) {
    aabb.center += delta;
}
void Object::Draw(ShaderProgram &shader) {
    if (objectModel == NULL) return;
    updatePositionInShader();
    objectModel->Draw(shader);
}

int Object::getModelLoc() {
    GLint prog = 0;
    glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
    return glGetUniformLocation(prog, "model");
}

void Object::updatePositionInShader() {
    glUniformMatrix4fv(getModelLoc(), 1, GL_FALSE, glm::value_ptr(this->modelMatrix));
}

void Object::setPosition(glm::vec3 position) {
    glm::vec3 deltaPosition = position - this->position;
    this->position = position;
    modelMatrix = glm::translate(modelMatrix,deltaPosition);
    updateAABB(deltaPosition);
}

void Object::setPositionFL(float x, float y, float z) {
    glm::vec3 deltaPosition = glm::vec3(x,y,x) - this->position;
    this->position = glm::vec3(x,y,z);
    modelMatrix = glm::translate(modelMatrix, deltaPosition);
    updateAABB(deltaPosition);
}

void Object::setPositionXYZ(int axis, float value) {
    glm::vec3 deltaPosition = position;
    if (axis == 0) this->position.x = value;
    if (axis == 1) this->position.y = value;
    if (axis == 2) this->position.z = value;
    deltaPosition = position - deltaPosition;
    modelMatrix = glm::translate(modelMatrix, deltaPosition);
    updateAABB(deltaPosition);
}