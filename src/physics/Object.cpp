#include "Object.h"
#include <unordered_set>

Object::Object(std::string UID, std::string modelFilePath, int staticFlag, float xInitial, float yInitial, float zInitial) {
    this->UID = UID;
    objectModel = new Model(modelFilePath);
    this->staticFlag = staticFlag;
    position = glm::vec3(xInitial, yInitial, zInitial);
    
    if (staticFlag == 1) {
        inverseMass = 0;
    } else {
        (inverseMass = 1.0f);
    }
    
    orientation = glm::quat(1.0, 0.0, 0.0, 0.0);
    linearDamping = 0.75f;
    forceAcc = glm::vec3(0.0f, 0.0f, 0.0f);
    acceleration = glm::vec3(0.0f, 0.0f, 0.0f);
    velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    modelMatrix = glm::mat4(1.0f);
    modelMatrix = glm::translate(modelMatrix, position); // set to initial position
    setAABB();
}

Object::Object(std::string UID, std::string modelFilePath) { // helpful for creating objects that are instantiated later
    this->UID = UID;
    objectModel = new Model(modelFilePath);
}

void Object::setAABB() {
    // this function creates memory leaks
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
    std::string output = "position of " + UID + ": " + glm::to_string(position) + "\nvelocity of " + 
    UID + ": " + glm::to_string(velocity) + "\nforceAcc: " + glm::to_string(forceAcc) + "\nduration: " + std::to_string(duration) + "\n";
    if (outputHistoryObj_.count(output) == 0 && staticFlag == 0) {
        std:: cout << output << std:: endl;
        outputHistoryObj_.insert(output);
    }
    modelMatrix = glm::translate(modelMatrix, deltaPosition);
    position += deltaPosition;
    aabb.center += deltaPosition;

    forceAcc = glm::vec3(0.0f);
}

void Object::Draw(ShaderProgram &shader) {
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