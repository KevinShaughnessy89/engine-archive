#include "Camera.h"

Camera::Camera() {

    cameraSpeed = 0.05f;

    cameraPOS = glm::vec3(0.0f, 0.0f, 3.0f);
    cameraTarget = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraDirection = glm::normalize(cameraPOS - cameraTarget);
    cameraFront = glm::vec3(0.0f, 0.0f, -1.0f);
    worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
    cameraRight = glm::normalize(glm::cross(worldUp, cameraDirection));
    cameraUp = glm::normalize(glm::cross(cameraDirection, cameraRight));
    yaw = 0.0f;
    pitch = 0.0f;
    // Initial camera location
    glm::mat4 view = glm::mat4(1.0f);
    viewMatrix = glm::translate( view, glm::vec3(0.0f, 0.0f, -3.0f) );

    glm::mat4 projection = glm::mat4(1.0f);
    projectionMatrix = glm::perspective( glm::radians(45.0f), 800.0f/ 600.0f, 0.1f, 100.0f );
}

Camera::~Camera() {
    
}

void Camera::recalculateViewMatrix() {
    viewMatrix = glm::lookAt(cameraPOS, cameraPOS + cameraFront, cameraUp);
    updateCameraVectors();
}

void Camera::setDirection(float x, float y, float z) {
    cameraDirection = glm::vec3(x,y,z);
    updateCameraVectors();
}

void Camera::setCameraUp() {
    cameraUp = glm::normalize(glm::cross(cameraDirection, cameraRight));
    updateCameraVectors();
}

void Camera::setCameraFront(float x, float y, float z) {
    cameraFront = glm::vec3(x,y,z);
    updateCameraVectors();;
}

void Camera::setYaw(float value) {
    yaw = value;
    updateCameraVectors();
}

void Camera::setPitch(float value) {
    pitch = value;
    updateCameraVectors();
}

void Camera::updateCameraVectors() {
        glm::vec3 front;
        front.x = cos(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.z = sin(glm::radians(yaw)) * cos(glm::radians(pitch));
        front.y = sin(glm::radians(pitch));
        cameraFront = glm::normalize(front);
        cameraRight = glm::normalize(glm::cross(cameraFront, worldUp));  // normalize the vectors, because their length gets closer to 0 the more you look up or down which results in slower movement.
        cameraUp    = glm::normalize(glm::cross(cameraRight, cameraFront));
}

void Camera::sendMatricesToShader() {
    glUniformMatrix4fv( getViewLoc(), 1, GL_FALSE, glm::value_ptr(this->viewMatrix) );
    glUniformMatrix4fv( getProjectionLoc(), 1, GL_FALSE, glm::value_ptr(this->projectionMatrix));
}



void Camera::moveDown() {
    cameraPOS -= cameraSpeed * cameraFront;
    std::cout << glm::to_string(cameraPOS) << " moveDown()" << std::endl;
    recalculateViewMatrix();
}

void Camera::moveRight() {
    cameraPOS += glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    recalculateViewMatrix();
}

void Camera::moveUp() { 
    cameraPOS += cameraSpeed * cameraFront;
    recalculateViewMatrix();
}

void Camera::moveLeft() {
    cameraPOS -= glm::normalize(glm::cross(cameraFront, cameraUp)) * cameraSpeed;
    recalculateViewMatrix();
}
