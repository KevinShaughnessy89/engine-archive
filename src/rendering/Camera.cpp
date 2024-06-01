#include "Camera.h"

// have to assign pointer values at runtime, thus the lambda
void Camera::insertCallbackFunction(int key, void(Camera::*function)()) { // member function pointer
    cameraKeyBindings.emplace(key, [this, function]() {(this->*function)(); }); // lambda function references runtime object through this pointer
}

void Camera::setcameraKeyBindings() {
  insertCallbackFunction(GLFW_KEY_W, &Camera::linearAccelerationUp);
  insertCallbackFunction(GLFW_KEY_A, &Camera::linearAccelerationLeft);
  insertCallbackFunction(GLFW_KEY_S, &Camera::linearAccelerationDown);
  insertCallbackFunction(GLFW_KEY_D, &Camera::linearAccelerationRight);
}

void Camera::pollKeyboardEvents() {
    for ( int i = 0; i < GLFW_KEY_LAST; i++ ) {
        if (keyState[i].isPressed && !keyState[i].isReleased) {
            auto iter = cameraKeyBindings.find(i);
            iter->second();
        }
            updateMovementVectors();

    }
}

Camera::~Camera() {}
Camera::Camera() {
    cameraPOS = glm::vec3(0.0f, 0.0f, 3.0f);
    cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraDirection = glm::normalize(cameraPOS - cameraTarget);
    cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
    worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
    cameraRight = glm::normalize(glm::cross(worldUp, cameraDirection));
    cameraUp = glm::normalize(glm::cross(cameraDirection, cameraRight));
    cameraVelocity = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraAcceleration = glm::vec3(0.0f, 0.0f, 0.0f);
    yaw = 0.0f;
    pitch = 0.0f;
    mouseSensitivity = 1.0f;
    // Initial camera location
    glm::mat4 view = glm::mat4(1.0f);
    viewMatrix = glm::translate( view, glm::vec3(0.0f, 0.0f, -3.0f) );
    linearDamping = 0.1;

    glm::mat4 projection = glm::mat4(1.0f);
    projectionMatrix = glm::perspective(glm::radians(45.0f), (float)640 / (float)480, 0.1f, 100.0f);
    updateCameraAABB();
    setcameraKeyBindings();
}

void Camera::updateCameraAABB() {
    cameraAABB.center = glm::vec3(cameraPOS);
    float rad[3] = { 1.0f, 1.0f, 1.0f };
    for (int i = 0; i < 3; ++i) {
        cameraAABB.r[i] = rad[i];
    } 
}

void Camera::recalculateViewMatrix() {
    viewMatrix = glm::lookAt(cameraPOS, cameraPOS + cameraFront, cameraUp);
}

void Camera::Tick() {
    pollKeyboardEvents();
    updateMovementVectors();
    updateOrientationVectors();
    recalculateViewMatrix();
    updateCameraAABB();
    sendMatricesToShader();
}

void Camera::updateMovementVectors() {
        //std::cout << "got in updateMovementVectors() - cameraAcceleration: " << glm::to_string(cameraAcceleration) << " lastFrameTime: " << lastFrameTime << std::endl;
        const float fixedTimeStep = 0.00001f;
        cameraVelocity += cameraAcceleration * fixedTimeStep;
        cameraVelocity *= std::pow(cameraVelocity, linearDamping)
        cameraPOS += cameraVelocity * fixedTimeStep;
        recalculateViewMatrix();
        //viewMatrix = glm::translate(viewMatrix, cameraPOS);
        updateCameraAABB();
}

void Camera::updateOrientationVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        cameraFront = glm::normalize(front);
        cameraRight = glm::normalize(glm::cross(cameraFront, worldUp));  // normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
        cameraUp    = glm::normalize(glm::cross(cameraRight, cameraFront));
        recalculateViewMatrix();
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

void Camera::linearAccelerationDown() {
    if (cameraAcceleration.z <= ACCELERATION_MAX) {
        //std:: cout << "is camera acceleratio greater than max: " << (cameraAcceleration.z <= ACCELERATION_MAX) << std::endl;
        cameraAcceleration.z += ACCELERATION_SPEED;
        updateMovementVectors();
    }
}

void Camera::linearAccelerationRight() {
    if (cameraAcceleration.x <= ACCELERATION_MAX) {
        cameraAcceleration.x += ACCELERATION_SPEED;
        updateMovementVectors();
    }
}

void Camera::linearAccelerationUp() {
    if (cameraAcceleration.z >= -ACCELERATION_MAX) {
        cameraAcceleration.z += -ACCELERATION_SPEED;
        updateMovementVectors();
    }
}

void Camera::linearAccelerationLeft() {
    if (cameraAcceleration.x >= -ACCELERATION_MAX) {
        cameraAcceleration.x += -ACCELERATION_SPEED;
        updateMovementVectors();
    }
}

void Camera::zeroAcceleration(Direction direction) {
    if (direction == UP) cameraAcceleration.z = 0.0f;
    if (direction == DOWN) cameraAcceleration.z = 0.0f;
    if (direction == RIGHT) cameraAcceleration.x = 0.0f;
    if (direction == LEFT) cameraAcceleration.x = 0.0f;
}

std::unordered_set<std::string> outputHistory_;
void Camera::DEBUGVARIABLES_CAMERA() {
    std::string output = "cameraFront: " + glm::to_string(cameraFront) + "\n" +
    "cameraPOS: " + glm::to_string(cameraPOS) + "\n" +
    "cameraVelocity: " + glm::to_string(cameraVelocity) + "\n" +
    "cameraAcceleration " + glm::to_string(cameraAcceleration);

    if (outputHistory_.count(output) == 0) {
        std::cout << output << std::endl;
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