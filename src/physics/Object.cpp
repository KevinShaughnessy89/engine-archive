#include "Object.h"

Object::Object(std::string UID, std::string modelFilePath, int staticFlag, float xInitial, float yInitial, float zInitial) {
    this->UID = UID;
    objectModel = new Model(modelFilePath);
    this->staticFlag = staticFlag;
    position = glm::vec3(xInitial, yInitial, zInitial);
    mass = 1.0f;
    inverseMass = 1.0f;
    orientation = glm::quat(1.0, 0.0, 0.0, 0.0);
    inverseInertiaTensor = glm::mat3x3(1.0f);
    inverseInertiaTensorWorld = glm::mat3x3(1.0f);
    linearDamping = 0.5f;
    forceAcc = glm::vec3(0.0f, 0.0f, 0.0f);
    acceleration = glm::vec3(0.0f, 0.0f, 0.0f);
    velocity = glm::vec3(0.0f, 0.0f, 0.0f);
    modelMatrix = glm::mat4(1.0f);
    modelMatrix = glm::translate(modelMatrix, position); // set to initial position
    setAABB();
}

void Object::setAABB() {
    // this function creates memory leaks
    float* max = objectModel->getMaxCoordinates();
    float* min = objectModel->getMinCoordinates();
    for (int i = 0; i < 3; i++) std::cout << max[i];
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

    aabb.center = center;
    for (int i = 0; i < 3; ++i) {
        aabb.r[i] = r[i];
    }
}

void Object::setInverseInertiaTensor(glm::mat3x3 inertiaTensor) { // need to figure out how to get the inverse
    inverseInertiaTensor = glm::inverse(inertiaTensor);
}

void Object::addForceAtPoint(const glm::vec3 &force, const glm::vec4 &point) {
    glm::vec3 pt(1.0f);
    pt.x -= position.x;
    pt.y -= position.y;
    pt.z -= position.z;
    
    forceAcc += force;
    torqueAcc += force * pt;
}

/*void Object::addForceAtBodyPoint(const glm::vec3 &force, const glm::vec4 &point) {
    glm::vec4 pt = getPointInWorldSpace(point);
    addForceAtPoint(force, pt);
}*/

void Object::linearMove(glm::vec3 target) {
    modelMatrix = glm::translate(modelMatrix, target);
}

void Object::rotate(float degrees, glm::vec3 axis) {
    modelMatrix = glm::rotate(modelMatrix, glm::radians(degrees), axis);
}

void Object::calculateDerivedData() {
    
    orientation = glm::normalize(orientation);

    //transformInertiaTensor(inverseInertiaTensorWorld, orientation, inverseInertiaTensor, transformMatrix );
}




void Object::clearForceAccumulators() {
    forceAcc = glm::vec3(0.0f);
    torqueAcc = glm::vec3(0.0f);
}

void Object::integrate(float duration) {
    std::cout << "Got in integrate\n";
    // Calculate linear acceleration from force inputs.
    glm::vec3 lastFrameAcceleration = acceleration;
    lastFrameAcceleration += forceAcc * inverseMass;

    // Calculate angular acceleration from torque inputs.
    //glm::vec3 lastFrameAngularAcceleration = angularAcceleration;
    //angularAcceleration += torqueAcc * inverseInertiaTensor;
    
    // Adjust velocities.
    // Update linear velocity from both acceleration and impulse.
    velocity += lastFrameAcceleration * duration;
    // Update angular velocity from both acceleration and impulse.
    //angularVelocity += angularAcceleration * duration;
    
    // Impose drag.
    velocity *= pow(linearDamping, duration);
    std::cout << "velocity: " << glm::to_string(velocity);
    //angularVelocity *= pow(angularDamping, duration);
    
    // Adjust positions.
    // Update linear position.
    position += velocity * duration;
    
    modelMatrix = glm::translate(modelMatrix, position);

    // Update angular position.
    //orientation.x += angularVelocity.x * duration;
    //orientation.y += angularVelocity.y * duration;
    //orientation.z += angularVelocity.z * duration;

    
    // Normalize the orientation, and update the matrices with the new
    // position and orientation.
    //calculateDerivedData();
    
    // Clear accumulators.
    clearForceAccumulators();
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