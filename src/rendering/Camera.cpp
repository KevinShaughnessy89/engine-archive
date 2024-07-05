#include "Camera.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"

const glm::vec3 WORLD_RIGHT_AXIS = glm::vec3(1.0f, 0.0f, 0.0f);
const glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
const glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, 1.0f);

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

void Camera::insertCallbackFunction(int key, void(Camera::*function)(float)) { 
    cameraKeyBindings.emplace(key, [this, function](float deltaTime) {
            (this->*function)(deltaTime);
        });
}

void Camera::setCameraKeyBindings() {
  insertCallbackFunction(GLFW_KEY_W, &Camera::moveForward);
  insertCallbackFunction(GLFW_KEY_A, &Camera::moveLeft);
  insertCallbackFunction(GLFW_KEY_S, &Camera::moveBackward);
  insertCallbackFunction(GLFW_KEY_D, &Camera::moveRight);
  //insertCallbackFunction(GLFW_KEY_F, &Camera::toggleFreelook);
}

 void Camera::onKeyEvent(int key, int scancode, int action, int mods) {
    std::cout << "key event!" << std::endl;
//             cameraKeyBindings[key]();
// 			Update();
}

void Camera::onContinuousInput(float deltaTime, const KeyHandling& keyHandler) {
    for (const auto& [key, func] : cameraKeyBindings) {
        if (keyHandler.isKeyPressed(key)) {
            func(deltaTime);
        }
    }
    Update();
}

double lastX = Config::SCREEN_HEIGHT / 2.0;
double lastY = Config::SCREEN_WIDTH / 2.0;
void Camera::mouseCursorEvent(double xposIn, double yposIn) {
    float xpos = static_cast<float>(xposIn);
    float ypos = static_cast<float>(yposIn);
    
    if (firstMouse == true) {
        lastX      = xpos;
        lastY      = ypos;
        firstMouse = false;
    }

    float xoffset = lastX - xpos;
    float yoffset = lastY - ypos;

    lastX = xpos;
    lastY = ypos;

    float pitchFactor = cos(glm::abs(xoffset));   
    setYaw(yaw + glm::radians(xoffset));
    setPitch(pitch + glm::radians(yoffset));

    // update Front, Right and Up Vectors using the updated Euler angles
    Update();
}

Camera:: ~Camera() {}
Camera:: Camera() {
    cameraPOS          = glm::vec3(0.0f, 0.0f, -1.0f);
	deltaCameraPOS     = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraForward    = glm::vec3(0.0f, 0.0f, -1.0f);
	cameraRight = glm::cross(cameraForward, WORLD_UP_AXIS);
	cameraUp = WORLD_UP_AXIS;
    cameraTarget       = glm::vec3(0.0f, 0.0f, 0.0f);
	orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    yaw                 = 0.0f;
    pitch              = 0.0f;
    // Initial camera location
    viewMatrix = glm::translate( glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -3.0f) );
    bool firstMouse = true;
    updateCameraAABB();
    setCameraKeyBindings();
}

void Camera::Update() {
	glm::quat pitchQuat = glm::angleAxis(pitch, cameraRight);
	glm::quat yawQuat = glm::angleAxis(yaw, WORLD_UP_AXIS);
  
	orientation = pitchQuat * yawQuat;
	orientation = glm::normalize(orientation) ;

	cameraForward = glm::rotate(orientation, cameraForward); // normalizing these messes up pitch boundary
	cameraRight = glm::cross(cameraForward, WORLD_UP_AXIS);
	cameraUp = glm::cross(cameraForward, cameraRight);
	cameraPOS += deltaCameraPOS;
	cameraTarget = cameraPOS + cameraForward * 1.0f;

	//damping for smooth camera, if off or too low causes gimbal lock/erratic movement issues
	yaw *= 0.75f;
	pitch *= 0.75f;
	deltaCameraPOS = deltaCameraPOS * 0.75f;

	viewMatrix = glm::lookAt(cameraPOS, cameraTarget, WORLD_UP_AXIS);
}

void Camera::initCameraAABB() {
    cameraAABB.center = glm::vec3(cameraPOS);
    float rad[3]            = { 1.0f, 1.0f, 1.0f };
    for (int i = 0; i < 3; ++i) {
        cameraAABB.r[i] = rad[i];
    } 
}

void Camera::updateCameraAABB() {
	cameraAABB.center = glm::vec3(cameraPOS);
}

void Camera::moveForward(float deltaTime) {
	std::cout << "in moveForward()" << std::endl;
	glm::vec3 movementVector;

	if (cameraMode == FREE) {
		movementVector = cameraForward;
	}
	if (cameraMode == FIXED) {
		movementVector = glm::vec3(cameraForward.x, 0.0f, cameraForward.z);
		if (glm::length(movementVector) > 0.001f) {
			movementVector = glm::normalize(movementVector);
		} else movementVector = lastValidMovementDirection;
	}

	deltaCameraPOS += movementVector * cameraSpeed * deltaTime;

	if (cameraMode == FIXED && glm::length(movementVector) > 0.001f) {
		lastValidMovementDirection = movementVector;
	}
}

void Camera::moveBackward(float deltaTime) {
	std::cout << "in moveBackward()" << std::endl;
	glm::vec3 movementVector;

	if (cameraMode == FREE) {
		movementVector = cameraForward;
	}
	if (cameraMode == FIXED) {
		movementVector = glm::vec3(cameraForward.x, 0.0f, cameraForward.z);
		if (glm::length(movementVector) > 0.001f) {
			movementVector = glm::normalize(movementVector);
		} else movementVector = lastValidMovementDirection;
	}

	deltaCameraPOS -= movementVector * cameraSpeed * deltaTime;

	if (cameraMode == FIXED && glm::length(movementVector) > 0.001f) {
		lastValidMovementDirection = movementVector;
	}
}

// doesn't work very well near 90 degrees of pitch
void Camera::moveRight(float deltaTime) {
    std::cout << "in moveRight()" << std::endl;

    glm::vec3 movementVector;

    if (cameraMode == FREE) {
        movementVector = glm::cross(cameraForward, cameraUp);
    }
    if (cameraMode == FIXED) {
        movementVector = glm::cross(cameraUp, glm::vec3(cameraForward.x, 0.0f, cameraForward.z));
        //movementVector = glm::vec3(right.x, 0.0f, right.z);
        if (glm::length(movementVector) > 0.001f) {
            movementVector = glm::normalize(movementVector);
        } else {
            movementVector = lastValidMovementDirection;
        }
    }

    deltaCameraPOS += movementVector * cameraSpeed * deltaTime;

    if (cameraMode == FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

// doesn't work very well near 90 degrees of pitch
void Camera::moveLeft(float deltaTime) {
	std::cout << "in moveLeft()" << std::endl;
    glm::vec3 movementVector;

    if (cameraMode == FREE) {
        movementVector = glm::cross(cameraUp, cameraForward);
    }
    if (cameraMode == FIXED) {
    	movementVector = glm::cross(cameraUp, glm::vec3(cameraForward.x, 0.0f, cameraForward.z));
        //movementVector = glm::vec3(right.x, 0.0f, right.z);
        if (glm::length(movementVector) > 0.001f) {
            movementVector = glm::normalize(movementVector);
        } else {
            movementVector = lastValidMovementDirection;
        }
    }

    deltaCameraPOS -= movementVector * cameraSpeed * deltaTime;

    if (cameraMode == FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

void Camera::setPitch(float radians) {
	radians = glm::clamp(radians, -glm::radians(maxPitchRate), glm::radians(maxPitchRate));
    pitch += radians;
	pitch = glm::clamp(pitch, glm::radians(-89.0f), glm::radians(89.0f));
}

void Camera::setYaw(float radians) {
	radians = glm::clamp(radians, -maxYawRate, maxYawRate);
	yaw += radians;

	// keeps yaw value from being excessive
	if (yaw > glm::radians(360.0f)) 
		yaw -= glm::radians(360.0f);
	else if (yaw < glm::radians((-360.0f))) 
		yaw += glm::radians(360.0f);
}

void Camera::sendMatricesToShader() {
    glUniform3fv( getViewPosLoc() , 1, glm::value_ptr(cameraForward));
    glUniformMatrix4fv( getViewLoc(), 1, GL_FALSE, glm::value_ptr(this->viewMatrix) );
}

std:: unordered_set<std:: string> outputHistory_;
void Camera:: DEBUGVARIABLES_CAMERA() {
    std::string output = "cameraForward: " + glm:: to_string(cameraForward) + "\n" +
    "cameraPOS: "         + glm::to_string(cameraPOS) + "\n";
    if (outputHistory_.count(output) == 0) {
        std:: cout << output << std:: endl;
        outputHistory_.insert(output);
    }
}