#include "Camera.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"

Camera CameraManager;

int keyCodesToCheck[] = { GLFW_KEY_A, GLFW_KEY_S, GLFW_KEY_D, GLFW_KEY_W , GLFW_KEY_F };

void Camera::toggleFreelook() {
	std::cout << "TOGGLE TOGGLE" << std::endl;
	if (cameraMode == FIXED) {
		cameraMode = FREE;
	}
	else {
		cameraMode = FIXED;
	}
	std::cout << "cameraMode " << cameraMode << std::endl;
}

// have to assign pointer values at runtime, thus the lambda
void Camera::insertCallbackFunction(int key, void(Camera::*function)()) { // member function pointer
    cameraKeyBindings.emplace(key, [this, function]() {(this->*function)(); }); // lambda function references runtime object through this pointer
}

void Camera::setCameraKeyBindings() {
  insertCallbackFunction(GLFW_KEY_W, &Camera::moveForward);
  insertCallbackFunction(GLFW_KEY_A, &Camera::moveLeft);
  insertCallbackFunction(GLFW_KEY_S, &Camera::moveBackward);
  insertCallbackFunction(GLFW_KEY_D, &Camera::moveRight);
  insertCallbackFunction(GLFW_KEY_F, &Camera::toggleFreelook);
}

void Camera::pollKeyboardEvents() {
    for ( int keyCode : keyCodesToCheck ) {
        if (keyState[keyCode].isPressed && !keyState[keyCode].isReleased) {
            auto iter = cameraKeyBindings.find(keyCode);
            iter->second();
			Update();
        }
    }
}

Camera:: ~Camera() {}
Camera:: Camera() {
    cameraPOS          = glm::vec3(0.0f, 0.0f, -1.0f);
	deltaCameraPOS     = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraDirection    = glm::vec3(0.0f, 0.0f, -1.0f);
    cameraLookAt       = glm::vec3(0.0f, 0.0f, 0.0f);
    worldUp            = glm::vec3(0.0f, 1.0f, 0.0f);
    yaw                 = 0.0f;
    pitch              = 0.0f;
    // Initial camera location
    glm::mat4 view  = glm::mat4(1.0f);
         viewMatrix = glm::translate( view, glm::vec3(0.0f, 0.0f, -3.0f) );

    glm::mat4 projection  = glm::mat4(1.0f);
         projectionMatrix = glm::perspective(glm::radians(45.0f), (float)640 / (float)480, 0.1f, 100.0f);
    updateCameraAABB();
    setCameraKeyBindings();
}

const float HEAD_HEIGHT = 1.0f;

void Camera::Update() {
	cameraDirection = glm::normalize(cameraLookAt - cameraPOS);
	glm::vec3 axis = glm::cross(cameraDirection, worldUp);
	glm::quat pitchQuat = glm::angleAxis(pitch, axis);
	glm::quat yawQuat = glm::angleAxis(yaw, worldUp);
	glm::quat orientation = pitchQuat * yawQuat;
	orientation = glm::normalize(orientation);
	cameraDirection = glm::rotate(orientation, cameraDirection);
	cameraPOS += deltaCameraPOS;
	cameraLookAt = cameraPOS + cameraDirection * 1.0f;
	//damping for smooth camera, if off or too low causes gimbal lock/erratic movement issues
	maxyawRate = glm::radians(15.0f); // input in degrees
	maxPitchRate = glm::radians(15.0f);
	yaw *= 0.75f;
	pitch *= 0.75f;
	deltaCameraPOS = deltaCameraPOS * 0.75f;
	viewMatrix = glm::lookAt(cameraPOS, cameraLookAt, worldUp);
	}

void Camera::updateCameraAABB() {
          cameraAABB.center = glm::vec3(cameraPOS);
    float rad[3]            = { 1.0f, 1.0f, 1.0f };
    for (int i = 0; i < 3; ++i) {
        cameraAABB.r[i] = rad[i];
    } 
}

void Camera::moveForward() {
	if (cameraMode == FREE) {
		deltaCameraPOS += cameraDirection * cameraSpeed;
	}
	if (cameraMode == FIXED) {
		deltaCameraPOS.x += cameraDirection.x * cameraSpeed;
		deltaCameraPOS.z += cameraDirection.z * cameraSpeed;
	}
}

void Camera::moveBackward() {
	if (cameraMode == FREE) {
		deltaCameraPOS -= cameraDirection * cameraSpeed;
	}
	if (cameraMode == FIXED) {
		deltaCameraPOS.x -= cameraDirection.x * cameraSpeed;
		deltaCameraPOS.z -= cameraDirection.z * cameraSpeed;
	}
}

void Camera::moveRight() {
	deltaCameraPOS += glm::cross(cameraDirection, worldUp) * cameraSpeed;
}

void Camera::moveLeft() {
	deltaCameraPOS -= glm::cross(cameraDirection, worldUp) * cameraSpeed;
}

void Camera::setPitch(float radians) {
		//Check bounds with the max pitch rate so that we aren't moving too fast
	if (radians < -glm::radians(maxPitchRate)) {
		radians = -glm::radians(maxPitchRate);
	} else if (radians > glm::radians(maxPitchRate)) {
		radians = glm::radians(maxPitchRate);
	}
	
	pitch += radians;

	//Check bounds for the camera pitch
	if (pitch > glm::radians(360.0f)) {
		pitch -= glm::radians(360.0f);
	} else if (pitch < glm::radians(-360.0f)) {
		pitch += glm::radians(360.0f);
	}
}

void Camera::setYaw(float radians) {
	//Check bounds with the max yaw rate so that we aren't moving too fast
	if (radians < -maxyawRate) {
		radians = -maxyawRate;
	} else if (radians > maxyawRate) {
		radians = maxyawRate;
	}
	//This controls how the yaw is changed if the camera is pointed straight up or down
	//The yaw delta direction changes
	if (pitch > glm::radians(90.0f) && pitch < glm::radians(70.0f) || (pitch < glm::radians(-90.0f) && pitch > glm::radians(-270.0f))) {
		yaw -= radians;
	} else {
		yaw += glm::radians(radians);
	}
	//Check bounds for the camera yaw
	if (yaw > glm::radians(360.0f)) {
		yaw -= glm::radians(360.0f);
	} else if (yaw < glm::radians((-360.0f))) {
		yaw += glm::radians(360.0f);
	}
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
    std::string output = "cameraDirection: " + glm:: to_string(cameraDirection) + "\n" +
    "cameraPOS: "         + glm::to_string(cameraPOS) + "\n";
    if (outputHistory_.count(output) == 0) {
        std:: cout << output << std:: endl;
        outputHistory_.insert(output);
    }
}