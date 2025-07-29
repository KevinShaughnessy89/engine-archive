#include "CameraManager.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/ContactResolver.hpp"
#include "ShaderProgram.hpp"
#include "core/KeyHandling.hpp"
#include "environment/Terrain.hpp"
#include "core/EventManager.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "core/Core.hpp"
#include "rendering/DisplayManager.hpp"

const glm::vec3 WORLD_RIGHT_AXIS = glm::vec3(1.0f, 0.0f, 0.0f);
const glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
const glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, 1.0f);

void CameraManager::toggleFreelook(float deltaTime) {
	if (cameraMode == FIXED) {
		cameraMode = FREE;
        std::cout << "cameraMode " << "FREE" << std::endl;
	}
	else {
        std::cout << "cameraMode " << "FIXED" << std::endl;
		cameraMode = FIXED;
	}
}

void CameraManager::insertCallbackFunction(int key, void(CameraManager::*function)(float)) { 
    cameraKeyBindings.emplace(key, [this, function](float deltaTime) {
            (this->*function)(deltaTime);
        });
}

void CameraManager::setCameraKeyBindings() {
  insertCallbackFunction(GLFW_KEY_W, &CameraManager::moveForward);
  insertCallbackFunction(GLFW_KEY_A, &CameraManager::moveLeft);
  insertCallbackFunction(GLFW_KEY_S, &CameraManager::moveBackward);
  insertCallbackFunction(GLFW_KEY_D, &CameraManager::moveRight);
  insertCallbackFunction(GLFW_KEY_F, &CameraManager::toggleFreelook);
}

 void CameraManager::onKeyEvent(int key, int scancode, int action, int mods) {
            // cameraKeyBindings[key]();
			// Update();
}

void CameraManager::onContinuousInput(float deltaTime, const KeyHandling& keyHandler) {
    for (const auto& [key, func] : cameraKeyBindings) {
        if (keyHandler.isKeyPressed(key)) {
            func(deltaTime);
        }
    }
}

double lastX = Config::SCREEN_HEIGHT / 2.0;
double lastY = Config::SCREEN_WIDTH / 2.0;
void CameraManager::mouseCursorEvent(double xposIn, double yposIn) {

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
}

CameraManager:: ~CameraManager() {}
CameraManager:: CameraManager() {
    cameraPosition          = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraVelocity = glm::vec3(0.0f);
    cameraAcceleration = glm::vec3(0.0f);
	deltaCameraPOS     = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraForward    = glm::vec3(0.0f, 0.0f, -1.0f);
	cameraRight = glm::cross(cameraForward, WORLD_UP_AXIS);
	cameraUp = WORLD_UP_AXIS;
    cameraTarget       = cameraPosition;
    cameraLookAt = glm::vec3(0.0f, 0.0f, 0.0f);
	orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    yaw                 = 0.0f;
    pitch              = 0.0f;
    // Initial camera location
    viewMatrix = glm::translate( glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -3.0f) );
    firstMouse = true;
    cameraBarycentricPosition = glm::vec3(0.0f);
    wasGrounded = false;
    isGrounded = false;
    terminalVelocity = -12.0f;
    gravity = -3.0f;
    verticalVelocity = 0.0f;
    sphereRadius = 7.5f;
    setCameraKeyBindings();
    cameraSphere = new Sphere(
        {cameraPosition.x, cameraPosition.y + sphereRadius / 2.f, cameraPosition.z}, sphereRadius);
}

void CameraManager::init() {
}

void CameraManager::Update(float deltaTime) {
    float stopThreshold = 0.01f;
    float lerpFactor = 0.1f;

	glm::quat pitchQuat = glm::angleAxis(pitch, cameraRight);
	glm::quat yawQuat = glm::angleAxis(yaw, WORLD_UP_AXIS);
  
	orientation = pitchQuat * yawQuat;
	orientation = glm::normalize(orientation);

	cameraForward = glm::rotate(orientation, cameraForward); // normalizing these messes up pitch boundary
	cameraRight = glm::cross(cameraForward, WORLD_UP_AXIS);
	cameraUp = glm::cross(cameraRight, cameraForward);
    
    if (cameraMode == FIXED) {
        if (!isGrounded) {
            // std::cout << "not grounded" << std::endl;
            wasGrounded = false;
            verticalVelocity += gravity * (deltaTime / 10);
            verticalVelocity = std::clamp(verticalVelocity, 0.0f, terminalVelocity);
            cameraPosition.y += verticalVelocity * (deltaTime / 10);
            cameraTarget.y += verticalVelocity * (deltaTime / 10);
        }

        if (isGrounded && !wasGrounded) {
            verticalVelocity = 0.0f;
            cameraPosition = cameraPosition;
            cameraTarget = cameraPosition;
            wasGrounded = true;
        }

        if (isGrounded && wasGrounded) {
            cameraTarget += deltaCameraPOS;
            cameraTarget.y = terrainHeight + headHeight;
            // std::cout << "grounded" << std::endl;
            if (glm::length(cameraTarget - cameraPosition) > stopThreshold) {
                cameraPosition = glm::mix(cameraPosition, cameraTarget, lerpFactor);
            }            
        }
    } 
    else {
            cameraPosition += deltaCameraPOS;
    }

    cameraLookAt = cameraPosition + cameraForward;
    cameraSphere->update({cameraPosition.x, cameraPosition.y + sphereRadius / 2.f, cameraPosition.z});

    // std::cout << "Camera Forward (x): " << cameraForward.x << std::endl;
    // std::cout << "Camera height: " << cameraPosition.y << std::endl;
    // // std::cout << "CameraManager forward: (" << glm::to_string(glm::normalize(cameraForward)) << std::endl;
    // if (isGrounded) {
    //     std::cout << "Target Height: " << terrain->getTerrainHeight(cameraTarget, currentTriangle) + headHeight << std::endl;
    // }
	// damping for smooth camera, if off or too low causes gimbal lock/erratic movement issues
	yaw *= 0.75f;
	pitch *= 0.75f;
	deltaCameraPOS = deltaCameraPOS * 0.75f;

	viewMatrix = glm::lookAt(cameraPosition, cameraLookAt, WORLD_UP_AXIS);

    // DEBUGVARIABLES_CAMERA();
}

void CameraManager::setTerrainHeight(float newHeight) {
    terrainHeight = newHeight;
}

void CameraManager::moveForward(float deltaTime) {        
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

        deltaCameraPOS += movementVector * cameraSpeed * deltaTime * 1.0f;

        if (cameraMode == FIXED && glm::length(movementVector) > 0.001f) {
            lastValidMovementDirection = movementVector;
        }
}

void CameraManager::moveBackward(float deltaTime) {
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

        deltaCameraPOS -= movementVector * cameraSpeed * deltaTime * 1.0f;

        if (cameraMode == FIXED && glm::length(movementVector) > 0.001f) {
            lastValidMovementDirection = movementVector;
        }
}

// doesn't work very well near 90 degrees of pitch
void CameraManager::moveRight(float deltaTime) {
        glm::vec3 movementVector;

        if (cameraMode == FREE) {
            movementVector = glm::cross(cameraForward, cameraUp);
        }
        if (cameraMode == FIXED) {
            movementVector = glm::cross(cameraForward, glm::vec3(cameraUp.x, 0.0f, cameraUp.z));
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
void CameraManager::moveLeft(float deltaTime) {

        glm::vec3 movementVector;

        if (cameraMode == FREE) {
            movementVector = glm::cross(cameraForward, cameraUp);
        }
        if (cameraMode == FIXED) {
            movementVector = glm::cross(cameraForward, glm::vec3(cameraUp.x, 0.0f, cameraUp.z));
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
void CameraManager::setPitch(float radians) {
	radians = glm::clamp(radians, -glm::radians(maxPitchRate), glm::radians(maxPitchRate));
    pitch += radians;
	pitch = glm::clamp(pitch, glm::radians(-89.0f), glm::radians(89.0f));
}

void CameraManager::setYaw(float radians) {
	radians = glm::clamp(radians, -maxYawRate, maxYawRate);
	yaw += radians;

	// keeps yaw value from being excessive
	if (yaw > glm::radians(360.0f)) 
		yaw -= glm::radians(360.0f);
	else if (yaw < glm::radians((-360.0f))) 
		yaw += glm::radians(360.0f);
}

glm::mat4 CameraManager::getViewMatrix() {
    return this->viewMatrix;
}

glm::vec3 CameraManager::getCameraForward() {
    return this->cameraForward;
}

void CameraManager::setGroundedStatus(bool collisionDetected) { 
    isGrounded = collisionDetected;
}

std:: unordered_set<std:: string> outputHistory_;
void CameraManager:: DEBUGVARIABLES_CAMERA() {
    std::string output = "cameraForward: " + glm:: to_string(cameraForward) + "\n" +
    "cameraPosition: "         + glm::to_string(cameraPosition) + "\n";
    if (outputHistory_.count(output) == 0) {
        std:: cout << output << std:: endl;
        outputHistory_.insert(output);
    }
}