#include "Camera.h"

int keyCodesToCheck[] = { GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_W };

// have to assign pointer values at runtime, thus the lambda
void Camera::insertCallbackFunction(int key, void(Camera::*function)()) { // member function pointer
    cameraKeyBindings.emplace(key, [this, function]() {(this->*function)(); }); // lambda function references runtime object through this pointer
}

void Camera::setcameraKeyBindings() {
  insertCallbackFunction(GLFW_KEY_W, &Camera::moveForward);
  insertCallbackFunction(GLFW_KEY_A, &Camera::moveLeft);
  insertCallbackFunction(GLFW_KEY_S, &Camera::moveBackward);
  insertCallbackFunction(GLFW_KEY_D, &Camera::moveRight);
}

void Camera::pollKeyboardEvents() {
    for ( int keyCode : keyCodesToCheck ) {
        if (keyState[keyCode].isPressed && !keyState[keyCode].isReleased) {
            auto iter = cameraKeyBindings.find(keyCode);
            iter->second();
        } else if (!keyboardHeld) {
            zeroAcceleration();
        }
            updateMovementVectors();

    }
}

Camera:: ~Camera() {}
Camera:: Camera() {
    cameraPOS          = glm::vec3(0.0f, 0.0f, 3.0f);
    cameraTarget       = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraDirection    = glm::normalize(cameraPOS - cameraTarget);
    cameraFront        = glm::vec3(0.0f, 0.0f, -1.0f);
    worldUp            = glm::vec3(0.0f, 1.0f, 0.0f);
    cameraRight        = glm::normalize(glm::cross(worldUp, cameraDirection));
    cameraUp           = glm::cross(cameraDirection, cameraRight);
    cameraVelocity     = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraAcceleration = glm::vec3(0.0f, 0.0f, 0.0f);
    yaw                = 0.0f;
    pitch              = 0.0f;
    mouseSensitivity   = 1.0f;
    // Initial camera location
    glm::mat4 view  = glm::mat4(1.0f);
         viewMatrix = glm::translate( view, glm::vec3(0.0f, 0.0f, -3.0f) );

    glm::mat4 projection  = glm::mat4(1.0f);
         projectionMatrix = glm::perspective(glm::radians(45.0f), (float)640 / (float)480, 0.1f, 100.0f);
    updateCameraAABB();
    setcameraKeyBindings();
}

void Camera::updateCameraAABB() {
          cameraAABB.center = glm::vec3(cameraPOS);
    float rad[3]            = { 1.0f, 1.0f, 1.0f };
    for (int i = 0; i < 3; ++i) {
        cameraAABB.r[i] = rad[i];
    } 
}

void Camera::recalculateViewMatrix() {
    viewMatrix = glm::lookAt(cameraPOS, cameraPOS + cameraFront, cameraUp);
}

void Camera::updateMovementVectors() {
        cameraVelocity.x *= std::pow(std::abs(cameraVelocity.x), linearDamping);
        cameraVelocity.y *= std::pow(std::abs(cameraVelocity.y), linearDamping);
        cameraVelocity.z *= std::pow(std::abs(cameraVelocity.z), linearDamping);
        
        if (std::abs(cameraVelocity.x) < velocityMax)
            cameraVelocity.x += cameraAcceleration.x * velocityTimeStep;
        if (std::abs(cameraVelocity.y) < velocityMax)
            cameraVelocity.y += cameraAcceleration.y * velocityTimeStep;
        if (std::abs(cameraVelocity.z) < velocityMax)
            cameraVelocity.z += cameraAcceleration.z * velocityTimeStep;
        
        cameraPOS += cameraVelocity * positionTimeStep;
        
        recalculateViewMatrix();
        updateCameraAABB();
}

glm::vec3 Camera::getForwardVector() {
        glm:: vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        return front;    
}

void Camera::updateOrientationVectors() {
        glm::vec3 front  = getForwardVector();
             cameraFront = glm::normalize(front);
             cameraRight = glm::normalize(glm::cross(cameraFront, worldUp));      // normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
             cameraUp    = glm::normalize(glm::cross(cameraRight, cameraFront));
        recalculateViewMatrix();
}

void Camera::moveForward() {
    glm::vec3 front          = getForwardVector();
    glm::vec3 unitForward    = glm::normalize(front);
    cameraAcceleration      += unitForward * ACCELERATION_SPEED;
    updateMovementVectors();
}

void Camera::moveBackward() {
    glm::vec3 front          = getForwardVector();
    glm::vec3 unitForward    = glm::normalize(front);
         cameraAcceleration += unitForward * -ACCELERATION_SPEED;
    updateMovementVectors();
}

void Camera::moveRight() {
    glm::vec3 front          = getForwardVector();
    glm::vec3 cross          = glm::cross(front, cameraUp);
    glm::vec3 unitCross      = glm::normalize(cross);
         cameraAcceleration += unitCross * ACCELERATION_SPEED;
    updateMovementVectors();
}

void Camera::moveLeft() {
    glm::vec3 front          = getForwardVector();
    glm::vec3 cross          = glm::cross(front, cameraUp);
    glm::vec3 unitCross      = glm::normalize(cross);
         cameraAcceleration += unitCross * -ACCELERATION_SPEED;
    updateMovementVectors();
}

void Camera::zeroAcceleration() {
    cameraAcceleration.z = 0.0f;
    cameraAcceleration.x = 0.0f;
    cameraAcceleration.y = 0.0f;
}

void Camera::sendMatricesToShader() {
    #ifdef ENABLE_CAMERA_DEBUG_VARIABLES
    DEBUGVARIABLES_CAMERA();
    #endif
    #ifdef ENABLE_KEYBOARD_DEBUG_VARIABLES
    DEBUGVARIABLES_KEYBOARD();
    #endif
    glUniformMatrix4fv( getViewLoc(), 1, GL_FALSE, glm::value_ptr(this->viewMatrix) );
    glUniformMatrix4fv( getProjectionLoc(), 1, GL_FALSE, glm::value_ptr(this->projectionMatrix));
}

std:: unordered_set<std:: string> outputHistory_;
void Camera:: DEBUGVARIABLES_CAMERA() {
                          std::string output = "cameraFront: " + glm:: to_string(cameraFront) + "\n" +
    "cameraPOS: "         + glm::to_string(cameraPOS) + "\n" +
    "cameraVelocity: "    + glm::to_string(cameraVelocity) + "\n" +
    "cameraAcceleration " + glm::to_string(cameraAcceleration);

    if (outputHistory_.count(output) == 0) {
        std:: cout << output << std:: endl;
        outputHistory_.insert(output);
    }
}

void Camera::setDirection(float x, float y, float z) {
    cameraDirection = glm::vec3(x,y,z);
    updateOrientationVectors();
}

void Camera::setCameraUp() {
    cameraUp = glm::normalize(glm::cross(cameraDirection, cameraRight));
    updateOrientationVectors();
}

void Camera::setCameraFront(float x, float y, float z) {
    cameraFront = glm::vec3(x,y,z);
    updateOrientationVectors();;
}

void Camera::setYaw(float value) {
    yaw = value;
    updateOrientationVectors();
}

void Camera::setPitch(float value) {
    pitch = value;
    updateOrientationVectors();
}