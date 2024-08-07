#include "Camera.h"
#include "/home/kevinshaughnessy89/engine/src/collision/OBB.h"
#include "ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/environment/Terrain.h"

const glm::vec3 WORLD_RIGHT_AXIS = glm::vec3(1.0f, 0.0f, 0.0f);
const glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
const glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, 1.0f);

void Camera::toggleFreelook(float deltaTime) {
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
  insertCallbackFunction(GLFW_KEY_F, &Camera::toggleFreelook);
}

 void Camera::onKeyEvent(int key, int scancode, int action, int mods) {
//             cameraKeyBindings[key]();
// 			Update();
}

void Camera::onContinuousInput(float deltaTime, const KeyHandling& keyHandler) {
    for (const auto& [key, func] : cameraKeyBindings) {
        if (keyHandler.isKeyPressed(key)) {
            func(deltaTime);
        }
    }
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
}

Camera:: ~Camera() {}
Camera:: Camera() {
    cameraPosition          = glm::vec3(0.0f, 0.0f, 0.0f);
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
    firstMouse = true;
    isGrounded = false;
    terminalVelocity = -10.0f;
    terrainHeight = 20.0f;
    gravity = -9.81f;
    verticalVelocity = 0.0f;
    sphereRadius = 1.0f;
    cameraRay.origin = cameraPosition;
    glm::vec3 collisionSphereDisplacement = glm::vec3(1.0f);
    cameraRay.direction = glm::vec3(0.0f, -1.0f, 0.0f);
    // updateCameraAABB();
    setCameraKeyBindings();
}

void Camera::Update(float deltaTime) {
	glm::quat pitchQuat = glm::angleAxis(pitch, cameraRight);
	glm::quat yawQuat = glm::angleAxis(yaw, WORLD_UP_AXIS);
  
	orientation = pitchQuat * yawQuat;
	orientation = glm::normalize(orientation) ;

	cameraForward = glm::rotate(orientation, cameraForward); // normalizing these messes up pitch boundary
	cameraRight = glm::cross(cameraForward, WORLD_UP_AXIS);
	cameraUp = glm::cross(cameraRight, cameraForward);

    cameraPosition.x += deltaCameraPOS.x;
    cameraPosition.z += deltaCameraPOS.z;
    
    if (cameraMode == FIXED) {
        if (!isGrounded) {
            verticalVelocity += gravity * (deltaTime / 10);
            verticalVelocity = std::clamp(verticalVelocity, 0.0f, terminalVelocity);
            cameraPosition.y += verticalVelocity * (deltaTime / 10);
        }

        if (isGrounded) {
            verticalVelocity = 0.0f;
            cameraPosition.y = collisionSphereDisplacement.y;
            collisionSphereDisplacement = glm::vec3(0.0f);
        }
    } else {
        cameraPosition.y += deltaCameraPOS.y;
    }


    //cameraPosition.y = terrain->getWorldHeight(cameraPosition.x, cameraPosition.z) +  headHeight;
	cameraTarget = cameraPosition + cameraForward * 1.0f;
    //terrainHeight = terrain->getWorldHeight(cameraPosition.x, cameraPosition.z);

    //std::cout << "Camera position: (" << cameraPosition.x << ", " << cameraPosition.y << ", " << cameraPosition.z << ")" << std::endl;
    // std::cout << "Interpolated terrain height: " << terrainHeight << std::endl;

	//damping for smooth camera, if off or too low causes gimbal lock/erratic movement issues
	yaw *= 0.75f;
	pitch *= 0.75f;
	deltaCameraPOS = deltaCameraPOS * 0.75f;

	viewMatrix = glm::lookAt(cameraPosition, cameraTarget, WORLD_UP_AXIS);

    cameraRay.origin = cameraPosition;
    //std::cout << "origin: " << glm::to_string(cameraRay.origin) << std::endl;
    // std::cout << "direction: " << glm::to_string(cameraRay.direction) << std::endl;

}

// void Camera::initCameraAABB() {
//     cameraAABB.currentCenter = glm::vec3(cameraPosition);
//     float rad[3]            = { 1.0f, 1.0f, 1.0f };
//     for (int i = 0; i < 3; ++i) {
//         cameraAABB.r[i] = rad[i];
//     } 
// }

void Camera::setTerrain(Terrain* terrain) {
    this->terrain = terrain;
}

// void Camera::updateCameraAABB() {
// 	cameraAABB.currentCenter = glm::vec3(cameraPosition);
// }

void Camera::moveForward(float deltaTime) {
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
void Camera::moveLeft(float deltaTime) {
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

glm::mat4 Camera::getViewMatrix() {
    return this->viewMatrix;
}

glm::vec3 Camera::getCameraForward() {
    return this->cameraForward;
}

std:: unordered_set<std:: string> outputHistory_;
void Camera:: DEBUGVARIABLES_CAMERA() {
    std::string output = "cameraForward: " + glm:: to_string(cameraForward) + "\n" +
    "cameraPosition: "         + glm::to_string(cameraPosition) + "\n";
    if (outputHistory_.count(output) == 0) {
        std:: cout << output << std:: endl;
        outputHistory_.insert(output);
    }
}

// camera coordinate    ------ 
// distance to ground   |||||||
// if cameraPosition.y > headHeight + safety && distanceToGround > headHeight + safety
// condition grounded: distanceToGround > headHeight - safety && distanceToGround < headHeight + safety
void Camera::handleTerrainCollision(float distanceToGround, bool collided) {
    float safety = 0.50f;
    if (cameraPosition.y > headHeight + safety && distanceToGround > headHeight + safety) {
        isGrounded = false;
    }
    if (distanceToGround > headHeight - safety && distanceToGround < headHeight + safety) {
        isGrounded = true;
        terrainHeight = cameraPosition.y + (cameraPosition.y - distanceToGround);
    }
    
    if (distanceToGround < (headHeight - safety)) {
        isGrounded = true;
        terrainHeight = cameraPosition.y + distanceToGround;
    }
}

void Camera::handleTerrainCollisionSphere(glm::vec3 normal, float penetrationDepth) {
    collisionSphereDisplacement = normal * penetrationDepth;
}
