#include "Object.h"

Object::Object(std::string path) {
    
    objectModel = new Model(path);
    position.z = 1;
    transformMatrix[3][0] = 0;
    transformMatrix[3][1] = 0;
    transformMatrix[3][2] = 0;
    transformMatrix[3][3] = 1; 
}


// gotta go through this one
/*float Object::calculateMass() {

    float sumVolume = 0;
    float sumMass = 0;

    for (int i = 0; i < objectModel->meshes.size(); i++) { 
        for (int j = 0; j < objectModel->meshes.vertices.size()) {
            // calculates the volume based on signed tetrahedrons
            auto v321 = objectModel->meshes[i].vertices[3*j+2].position.x * objectModel->meshes[i].vertices[3*j+1].position.y * objectModel->meshes[i].vertices[3*j].position.z;
            auto v231 = objectModel->meshes[i].vertices[3*j+1].position.x * objectModel->meshes[i].vertices[3*j+2].position.y * objectModel->meshes[i].vertices[3*j].position.z;
            auto v312 = objectModel->meshes[i].vertices[3*j+2].position.x * objectModel->meshes[i]-vertices[3*j].position.y * objectModel->meshes[i].vertices[3*j+1].position.z;
            auto v132 = objectModel->meshes[i].vertices[3*j].position.x * objectModel->meshes[i]-vertices[3*j+2].position.y * objectModel->meshes[i].vertices[3*j+2].position.z;
            auto v213 = objectModel->meshes[i].vertices[3*j+1].position.x * objectModel->meshes[i]-vertices[3*j].position.y * objectModel->meshes[i].vertices[3*j+2].position.z;
            auto v123 = objectModel->meshes[i].vertices[3*j].position.x * objectModel->meshes[i]-vertices[3*j+1].position.y * objectModel->meshes[i].vertices[3*j+2].position.z;
            sumVolume += (1.0f/6.0f)*(-v321 + v231 + v312 - v132 - v213 + v123);
            sumMass += sumVolume * getDensity( objectModel->meshes[i]->texture.type );
        }
    }

    return sumMass;

}*/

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

void Object::addForceAtBodyPoint(const glm::vec3 &force, const glm::vec4 &point) {
    glm::vec4 pt = getPointInWorldSpace(point);
    addForceAtPoint(force, pt);
}

glm::vec4 Object::getPointInWorldSpace(glm::vec4 point) {
    return point * transformMatrix;
}

void Object::_calculateTransformMatrix(glm::mat4x4 &transformMatrix, const glm::vec4 &position, const glm::quat &orientation) {
    transformMatrix[0][0] = 1-2*orientation.y*orientation.y -
    2*orientation.z*orientation.z;
    transformMatrix[0][1] = 2*orientation.x*orientation.y -
    2*orientation.w*orientation.z;
    transformMatrix[0][2] = 2*orientation.x*orientation.z +
    2*orientation.w*orientation.y;
    transformMatrix[0][3] = position.x;
    transformMatrix[1][0] = 2*orientation.x*orientation.y +
    2*orientation.w*orientation.z;
    transformMatrix[1][1] = 1-2*orientation.x*orientation.x -
    2*orientation.z*orientation.z;
    transformMatrix[1][2] = 2*orientation.y*orientation.z -
    2*orientation.w*orientation.x;
    transformMatrix[1][3] = position.y;
    transformMatrix[2][0] = 2*orientation.x*orientation.z -
    2*orientation.w*orientation.y;
    transformMatrix[2][1] = 2*orientation.y*orientation.z +
    2*orientation.w*orientation.x;
    transformMatrix[2][2] = 1-2*orientation.x*orientation.x -
    2*orientation.y*orientation.y;
    transformMatrix[2][3] = position.z;
 }

void Object::calculateDerivedData() {
    
    orientation = glm::normalize(orientation);

    _transformInertiaTensor(inverseInertiaTensorWorld, orientation, inverseInertiaTensor, transformMatrix );
    _calculateTransformMatrix(transformMatrix, position, orientation);
}

inline void Object::_transformInertiaTensor(glm::mat3x3 &iitWorld, const glm::quat &q, const glm::mat3x3 &iitBody, const glm::mat4x4 &rotmat) {

    float t4 = rotmat[0][0]*iitBody[0][0]+
    rotmat[0][1]*iitBody[1][0]+
    rotmat[0][2]*iitBody[2][0];

    float t9 = rotmat[0][0]*iitBody[0][1]+
    rotmat[0][1]*iitBody[1][1]+
    rotmat[0][2]*iitBody[2][1];

    float t14 = rotmat[0][0]*iitBody[0][2]+
    rotmat[0][1]*iitBody[1][2]+
    rotmat[0][2]*iitBody[2][2];

    float t28 = rotmat[1][0]*iitBody[0][0]+
    rotmat[1][1]*iitBody[1][0]+
    rotmat[1][2]*iitBody[2][0];

    float t33 = rotmat[1][0]*iitBody[0][1]+
    rotmat[1][1]*iitBody[1][1]+
    rotmat[1][2]*iitBody[2][1];

    float t38 = rotmat[1][0]*iitBody[0][2]+
    rotmat[1][1]*iitBody[1][2]+
    rotmat[1][2]*iitBody[2][2];

    float t52 = rotmat[2][0]*iitBody[0][0]+
    rotmat[2][1]*iitBody[1][0]+
    rotmat[2][2]*iitBody[2][0];

    float t57 = rotmat[2][0]*iitBody[0][1]+
    rotmat[2][1]*iitBody[1][1]+
    rotmat[2][2]*iitBody[2][1];

    float t62 = rotmat[2][0]*iitBody[0][2]+
    rotmat[2][1]*iitBody[1][2]+
    rotmat[2][2]*iitBody[2][2];

    iitWorld[0][0] = t4*rotmat[0][0]+
    t9*rotmat[0][1]+
    t14*rotmat[0][2];

    iitWorld[0][1] = t4*rotmat[1][0]+
    t9*rotmat[1][1]+
    t14*rotmat[1][2];

    iitWorld[0][2] = t4*rotmat[2][0]+
    t9*rotmat[2][1]+
    t14*rotmat[2][2];

    iitWorld[1][0] = t28*rotmat[0][0]+
    t33*rotmat[0][1]+
    t38*rotmat[0][2];

    iitWorld[1][1] = t28*rotmat[1][0]+
    t33*rotmat[1][1]+
    t38*rotmat[1][2];

    iitWorld[1][2] = t28*rotmat[2][0]+
    t33*rotmat[2][1]+
    t38*rotmat[2][2];

    iitWorld[2][0] = t52*rotmat[0][0]+
    t57*rotmat[0][1]+
    t62*rotmat[0][2];

    iitWorld[2][1] = t52*rotmat[1][0]+
    t57*rotmat[1][1]+
    t62*rotmat[1][2];

    iitWorld[2][2] = t52*rotmat[2][0]+
    t57*rotmat[2][1]+
    t62*rotmat[2][2];
}


void Object::clearForceAccumulators() {
    forceAcc = glm::vec3(1.0f);
    torqueAcc = glm::vec3(1.0f);
}

void Object::integrate(float duration) {
    // Calculate linear acceleration from force inputs.
    glm::vec3 lastFrameAcceleration = acceleration;
    lastFrameAcceleration += forceAcc * inverseMass;

    // Calculate angular acceleration from torque inputs.
    glm::vec3 angularAcceleration = torqueAcc * inverseInertiaTensor;
    
    // Adjust velocities.
    // Update linear velocity from both acceleration and impulse.
    velocity += lastFrameAcceleration * duration;
    // Update angular velocity from both acceleration and impulse.
    angularVelocity += angularAcceleration * duration;
    
    // Impose drag.
    velocity *= pow(linearDamping, duration);
    angularVelocity *= pow(angularDamping, duration);
    
    // Adjust positions.
    // Update linear position.
    glm::vec4 temp(velocity, 0);
    position += temp * duration;
    // Update angular position.
    orientation.x += angularVelocity.x * duration;
    orientation.y += angularVelocity.y * duration;
    orientation.z += angularVelocity.z * duration;

    
    // Normalize the orientation, and update the matrices with the new
    // position and orientation.
    calculateDerivedData();
    
    // Clear accumulators.
    clearForceAccumulators();
}

void Object::draw(ShaderProgram &shader) {
    objectModel->Draw(shader);
}

void Object::updatePositionInShader() {
    glUniformMatrix4fv( 1 /*worldCoordinates*/, 1, GL_FALSE, glm::value_ptr(this->position));

}