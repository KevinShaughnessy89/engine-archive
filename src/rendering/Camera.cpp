#include "Camera.h"

#define ENABLE_CAMERA_DEBUG_VARIABLES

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
}

void Camera::updateCameraAABB() {
    cameraAABB.center = glm::vec3(cameraPOS);
    float rad[3] = { 1.0f, 1.0f, 1.0f };
    for (int i = 0; i < 3; ++i) {
        cameraAABB.r[i] = rad[i];
    } 
}

Camera::~Camera() {
    
}

void Camera::recalculateViewMatrix() {
    viewMatrix = glm::lookAt(cameraPOS, cameraPOS + cameraFront, cameraUp);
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

void Camera::updateMovementVectors() {
        cameraVelocity += cameraAcceleration * lastFrameTime;
        //cameraVelocity *= pow(linearDamping, duration);
        cameraPOS += cameraVelocity * lastFrameTime;
        updateCameraAABB();
        recalculateViewMatrix();
}

void Camera::updateOrientationVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        cameraFront = glm::normalize(front);
        cameraRight = glm::normalize(glm::cross(cameraFront, worldUp));  // normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
        cameraUp    = glm::normalize(glm::cross(cameraRight, cameraFront));
}

void Camera::sendMatricesToShader() {
    #ifdef ENABLE_CAMERA_DEBUG_VARIABLES
    DEBUGVARIABLES();
    #endif
    glUniformMatrix4fv( getViewLoc(), 1, GL_FALSE, glm::value_ptr(this->viewMatrix) );
    glUniformMatrix4fv( getProjectionLoc(), 1, GL_FALSE, glm::value_ptr(this->projectionMatrix));
}

void Camera::moveDown() {
    if (cameraAcceleration.z >= -2.0f) {
        cameraAcceleration += glm::vec3(0.0f, 0.0f, 0.00002f);
        updateMovementVectors();
    }
}

/*Using Look-At Modifiers: Some libraries like GLM offer functions like glm::translate that can be used in 
conjunction with glm::lookAt to achieve specific camera movements.
 These functions might provide more control over the linear translation aspect of camera motion.

TODO:   use glm::translate to create linear motion
        use enumerated boolean values
*/

void Camera::moveRight() {
    if (cameraAcceleration.x <= 0.2f) {
        cameraAcceleration += glm::vec3(0.00002f, 0.0f, 0.0f);
        updateMovementVectors();
    }
}

void Camera::moveUp() { 
    if (cameraAcceleration.z <= 2.0f) {
        cameraAcceleration += glm::vec3(0.0f, 0.0f, -0.00002f);
        updateMovementVectors();
    }
}

void Camera::moveLeft() {
    if (cameraAcceleration.x >= -0.02f) {
        cameraAcceleration += glm::vec3(-0.00002f, 0.0f, 0.0f);
        updateMovementVectors();
    }
}

std::unordered_set<std::string> outputHistory_;
void Camera::DEBUGVARIABLES() {
    std::string output = "cameraFront: " + glm::to_string(cameraFront) + "\n" +
    "cameraPOS: " + glm::to_string(cameraPOS) + "\n" +
    "cameraVelocity: " + glm::to_string(cameraVelocity) + "\n" +
    "cameraAcceleration " + glm::to_string(cameraAcceleration);

    if (outputHistory_.count(output) == 0) {
        std::cout << output << std::endl;
        outputHistory_.insert(output);
    }
}