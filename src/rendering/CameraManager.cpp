#include "CameraManager.hpp"

#include "ShaderProgram.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "core/Core.hpp"
#include "core/EventManager.hpp"
#include "core/FixedRateClock.hpp"
#include "core/Game.hpp"
#include "core/KeyHandling.hpp"
#include "environment/Terrain.hpp"
#include "rendering/DisplayManager.hpp"

glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 WORLD_RIGHT_AXIS = glm::cross(WORLD_FORWARD_AXIS, WORLD_UP_AXIS);

void CameraManager::toggleFreelook(double deltaTime) {
    if (cameraMode == CameraMode::FIXED) {
        cameraMode = CameraMode::FREE;
        std::cout << "cameraMode " << "CameraMode::FREE" << std::endl;
    } else {
        std::cout << "cameraMode " << "CameraMode::FIXED" << std::endl;
        cameraMode = CameraMode::FIXED;
    }
}

void CameraManager::insertCallbackFunction(int key, void (CameraManager::*function)(double)) {
    cameraKeyBindings.emplace(key,
                              [this, function](double deltaTime) { (this->*function)(deltaTime); });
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

void CameraManager::onContinuousInput(double deltaTime, const KeyHandling& keyHandler) {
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
        lastX = xpos;
        lastY = ypos;
        firstMouse = false;
    }

    float xOffset = xpos - lastX;
    float yOffset = lastY - ypos;  // reversed for typical "screen up is positive pitch"

    lastX = xpos;
    lastY = ypos;

    // float newYaw = yaw + glm::radians(xOffset);
    // std::cout << "xOffset: " << xOffset << " radians: " << glm::radians(xOffset)
    //           << " newYaw: " << newYaw << std::endl;

    setYaw(glm::radians(xOffset));
    setPitch(glm::radians(yOffset));

    // update Front, Right and Up Vectors using the updated Euler angles
}

CameraManager::~CameraManager() {
}

CameraManager::CameraManager() {
    cameraPosition = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraVelocity = glm::vec3(0.0f);
    cameraAcceleration = glm::vec3(0.0f);
    deltaCameraPOS = glm::vec3(0.0f, 0.0f, 0.0f);
    cameraForward = glm::vec3(0.0f, 0.0f, -1.0f);
    cameraRight = glm::cross(cameraForward, WORLD_UP_AXIS);
    cameraUp = WORLD_UP_AXIS;
    cameraTarget = cameraPosition;
    cameraLookAt = glm::vec3(0.0f, 0.0f, 0.0f);
    orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    yaw = 0.0f;
    pitch = 0.0f;
    // Initial camera location
    viewMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(0.0f, 0.0f, -3.0f));
    firstMouse = true;
    cameraBarycentricPosition = glm::vec3(0.0f);
    wasGrounded = false;
    isGrounded = false;
    terminalVelocity = -12.0f;
    gravity = -3.0f;
    verticalVelocity = 0.0f;
    sphereRadius = 1.5f;
    setCameraKeyBindings();
    cameraSphere = new Sphere(
        {cameraPosition.x, cameraPosition.y + sphereRadius / 2.f, cameraPosition.z}, sphereRadius);
}

void CameraManager::init() {
}

void CameraManager::Update(double deltaTime) {
    float stopThreshold = 0.01f;
    float lerpFactor = 0.1f;

    // Update orientation based on pitch/yaw changes
    glm::quat yawQuat = glm::angleAxis(yaw, WORLD_UP_AXIS);
    glm::vec3 localRight = glm::rotate(yawQuat, WORLD_RIGHT_AXIS);  // camera's local X after yaw
    glm::quat pitchQuat = glm::angleAxis(pitch, localRight);

    // std::cout << "pitch (deg): " << glm::degrees(pitch) << ", yaw (deg): " << glm::degrees(yaw)
    //           << std::endl;

    orientation = glm::normalize(pitchQuat * yawQuat);

    cameraForward = glm::normalize(glm::rotate(orientation, WORLD_FORWARD_AXIS));
    cameraRight = glm::normalize(glm::rotate(orientation, WORLD_RIGHT_AXIS));
    cameraUp = glm::normalize(glm::cross(cameraRight, cameraForward));

    if (cameraMode == CameraMode::FIXED) {
        if (!isGrounded) {
            wasGrounded = false;
            verticalVelocity += gravity * (deltaTime / 10);
            verticalVelocity = std::clamp(verticalVelocity, 0.0f, terminalVelocity);
            cameraPosition.y += verticalVelocity * (deltaTime / 10);
            cameraTarget.y += verticalVelocity * (deltaTime / 10);
            std::cout << "not grounded" << std::endl;
        }

        if (isGrounded && !wasGrounded) {
            std::cout << "grounding..." << std::endl;
            verticalVelocity = 0.0f;
            cameraPosition = cameraPosition;
            cameraTarget = cameraPosition;
            wasGrounded = true;
        }

        if (isGrounded && wasGrounded) {
            // cameraTarget = cameraPosition + deltaCameraPOS;
            // cameraTarget.y = cameraStates[2].cameraPosition.y;

            // glm::vec3 diff = cameraTarget - cameraPosition;

            // if (glm::dot(diff, diff) > stopThreshold * stopThreshold) {
            //     float alpha = 1.0f - std::exp(-lerpFactor * deltaTime);
            //     cameraPosition += diff * alpha;
            // } else {
            //     // cameraPosition = target;
            // }
            cameraPosition = cameraPosition + deltaCameraPOS;
        }
    } else {
        cameraPosition = cameraPosition + deltaCameraPOS;
    }

    cameraLookAt = cameraPosition + cameraForward;

    cameraSphere->update(
        glm::vec3(cameraPosition.x, cameraPosition.y + sphereRadius / 2.f, cameraPosition.z));

    deltaCameraPOS = glm::vec3(0.0f);

    // Create update message with current state
    CameraUpdateMessage updateMsg;
    updateMsg.originalCameraPosition = cameraPosition;
    updateMsg.cameraVelocity = cameraVelocity;
    updateMsg.cameraAcceleration = cameraAcceleration;
    updateMsg.cameraForward = cameraForward;
    updateMsg.cameraRight = cameraRight;
    updateMsg.cameraUp = cameraUp;
    updateMsg.cameraTarget = cameraTarget;
    updateMsg.cameraLookAt = cameraLookAt;
    updateMsg.orientation = orientation;
    updateMsg.yaw = yaw;
    updateMsg.pitch = pitch;
    updateMsg.wasGrounded = wasGrounded;
    updateMsg.isGrounded = isGrounded;
    updateMsg.verticalVelocity = verticalVelocity;
    updateMsg.mode = cameraMode;
    updateMsg.deltaTime = deltaTime;

    requestUpdate(updateMsg);

    // DEBUGVARIABLES_CAMERA();
}

void CameraManager::processUpdateQueue(float deltaTime) {
    // Process the most recent task (discard older ones if backed up)
    CameraUpdateMessage message;
    bool success = getCompletedUpdate(message);

    if (success && message.isComplete) processCompletedCollision(message);
}

void CameraManager::processCompletedCollision(CameraUpdateMessage newUpdate) {
    CameraState newState;

    // Position and movement
    newState.cameraPosition = newUpdate.updatedCameraPosition;
    newState.cameraPosition.y += headHeight;
    newState.cameraVelocity = newUpdate.cameraVelocity;
    newState.cameraAcceleration = newUpdate.cameraAcceleration;

    // Orientation vectors
    newState.cameraForward = newUpdate.cameraForward;
    newState.cameraRight = newUpdate.cameraRight;
    newState.cameraUp = newUpdate.cameraUp;
    newState.cameraTarget = newUpdate.cameraTarget;
    newState.cameraLookAt = newUpdate.cameraLookAt;

    // Rotation
    newState.orientation = newUpdate.orientation;
    newState.yaw = newUpdate.yaw;
    newState.pitch = newUpdate.pitch;

    // Physics state
    newState.wasGrounded = newUpdate.wasGrounded;
    newState.isGrounded = newUpdate.isGrounded;
    newState.verticalVelocity = newUpdate.verticalVelocity;

    // Existing members
    newState.isValid = true;

    cameraStates[0] = cameraStates[1].isValid ? cameraStates[1] : newState;
    cameraStates[1] = cameraStates[2].isValid ? cameraStates[2] : newState;
    cameraStates[2] = newState;

    this->isGrounded = newUpdate.isGrounded;
    this->wasGrounded = newUpdate.wasGrounded;
    this->cameraPosition.y = newUpdate.updatedCameraPosition.y;

    // std::cout << "updatedCameraPosition: " << newUpdate.updatedCameraPosition << std::endl;
    // std::cout << "new cameraPosition: " << this->cameraPosition << std::endl;
}

void CameraManager::setTerrainHeight(float newHeight) {
    terrainHeight = newHeight;
}

void CameraManager::moveForward(double deltaTime) {
    glm::vec3 movementVector;

    if (cameraMode == CameraMode::FREE) {
        movementVector = cameraForward;
    }
    if (cameraMode == CameraMode::FIXED) {
        movementVector = glm::vec3(cameraForward.x, 0.0f, cameraForward.z);
        if (glm::length(movementVector) > 0.001f) {
            movementVector = glm::normalize(movementVector);
        } else
            movementVector = lastValidMovementDirection;
    }

    deltaCameraPOS += movementVector * cameraSpeed * (float)deltaTime;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

void CameraManager::moveBackward(double deltaTime) {
    glm::vec3 movementVector;

    if (cameraMode == CameraMode::FREE) {
        movementVector = cameraForward;
    }
    if (cameraMode == CameraMode::FIXED) {
        movementVector = glm::vec3(cameraForward.x, 0.0f, cameraForward.z);
        if (glm::length(movementVector) > 0.001f) {
            movementVector = glm::normalize(movementVector);
        } else
            movementVector = lastValidMovementDirection;
    }

    deltaCameraPOS -= movementVector * cameraSpeed * (float)deltaTime * 1.0f;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

// doesn't work very well near 90 degrees of pitch
void CameraManager::moveRight(double deltaTime) {
    glm::vec3 movementVector;

    if (cameraMode == CameraMode::FREE) {
        movementVector = glm::cross(cameraForward, cameraUp);
    }
    if (cameraMode == CameraMode::FIXED) {
        movementVector = glm::cross(cameraForward, glm::vec3(cameraUp.x, 0.0f, cameraUp.z));
        // movementVector = glm::vec3(right.x, 0.0f, right.z);
        if (glm::length(movementVector) > 0.001f) {
            movementVector = glm::normalize(movementVector);
        } else {
            movementVector = lastValidMovementDirection;
        }
    }

    deltaCameraPOS += movementVector * cameraSpeed * (float)deltaTime;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

// doesn't work very well near 90 degrees of pitch
void CameraManager::moveLeft(double deltaTime) {
    glm::vec3 movementVector;

    if (cameraMode == CameraMode::FREE) {
        movementVector = glm::cross(cameraForward, cameraUp);
    }
    if (cameraMode == CameraMode::FIXED) {
        movementVector = glm::cross(cameraForward, glm::vec3(cameraUp.x, 0.0f, cameraUp.z));
        if (glm::length(movementVector) > 0.001f) {
            movementVector = glm::normalize(movementVector);
        } else {
            movementVector = lastValidMovementDirection;
        }
    }

    deltaCameraPOS -= movementVector * cameraSpeed * (float)deltaTime;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

float wrapAngle(float angle) {
    const float TWO_PI = glm::two_pi<float>();
    angle = fmod(angle, TWO_PI);
    if (angle < 0.0f) angle += TWO_PI;
    return angle;
}

void CameraManager::setPitch(float radians) {
    float delta = radians * mouseSensitivity;
    delta = glm::clamp(delta, -glm::radians(maxPitchRate), glm::radians(maxPitchRate));
    pitch += delta;
    pitch = glm::clamp(pitch, glm::radians(-89.0f), glm::radians(89.0f));
}

void CameraManager::setYaw(float radians) {
    float delta = -radians * mouseSensitivity;
    delta = glm::clamp(delta, -maxYawRate, maxYawRate);
    yaw += delta;

    yaw = wrapAngle(yaw);
}

glm::mat4 CameraManager::getViewMatrix(double currentTime) {
    bool toggleDebug = false;

    const CameraState& stateA = cameraStates[0];  // Older state (interpolation start)
    const CameraState& stateB = cameraStates[1];  // Newer state (interpolation end)

    if (!stateA.isValid || !stateB.isValid) {
        if (toggleDebug) {
            std::cout << "Invalid state: stateA.isValid=" << stateA.isValid
                      << ", stateB.isValid=" << stateB.isValid << std::endl;
        }
        return viewMatrix;
    }

    // if (glm::length(stateB.cameraPosition - stateA.cameraPosition) < 1e-3 &&
    //     glm::length(stateB.cameraLookAt - stateA.cameraLookAt) < 1e-3) {
    //     return glm::lookAtRH(stateB.cameraPosition, stateB.cameraLookAt, WORLD_UP_AXIS);
    // }

    double alpha = std::clamp(clock->getAlpha(currentTime), 0.0, 1.0);

    glm::vec3 lerpPosition =
        glm::mix(stateA.cameraPosition, stateB.cameraPosition, static_cast<float>(alpha));

    glm::quat q0 = glm::normalize(stateA.orientation);
    glm::quat q1 = glm::normalize(stateB.orientation);
    // if (glm::dot(q0, q1) < 0.0f) q1 = -q1;  // flip to guarantee shortest arc

    glm::quat slerpOrientation = glm::slerp(q0, q1, static_cast<float>(alpha));

    glm::vec3 lerpCameraForward = glm::normalize(glm::rotate(slerpOrientation, WORLD_FORWARD_AXIS));
    glm::vec3 lerpLookAt = lerpPosition + lerpCameraForward;

    // std::cout << "rendering with cameraPosition: " << lerpPosition << std::endl;
    // std::cout << "actual position: " << cameraPosition << std::endl;

    glm::mat4 result = glm::lookAtRH(lerpPosition, lerpLookAt, WORLD_UP_AXIS);

    if (toggleDebug) {
        std::cout << "Computed alpha: " << alpha << std::endl;
        std::cout << "stateA.cameraPosition: " << glm::to_string(stateA.cameraPosition)
                  << std::endl;
        std::cout << "stateB.cameraPosition: " << glm::to_string(stateB.cameraPosition)
                  << std::endl;
        std::cout << "lerpPosition: " << glm::to_string(lerpPosition) << std::endl;

        std::cout << "stateA.cameraLookAt: " << glm::to_string(stateA.cameraLookAt) << std::endl;
        std::cout << "stateB.cameraLookAt: " << glm::to_string(stateB.cameraLookAt) << std::endl;
        std::cout << "lerpLookAt: " << glm::to_string(lerpLookAt) << std::endl;

        std::cout << "viewMatrix (lookAt result): " << glm::to_string(result) << std::endl;
    }

    return result;
}

glm::vec3 CameraManager::getCameraForward() {
    return cameraForward;
}

void CameraManager::setGroundedStatus(bool collisionDetected) {
    isGrounded = collisionDetected;
}

std::unordered_set<std::string> outputHistory_;
void CameraManager::DEBUGVARIABLES_CAMERA() {
    std::string output = "cameraForward: " + glm::to_string(cameraForward) + "\n" +
                         "cameraPosition: " + glm::to_string(cameraPosition) + "\n";
    if (outputHistory_.count(output) == 0) {
        std::cout << output << std::endl;
        outputHistory_.insert(output);
    }
}

void CameraManager::smoothYTransition(float& input) {
    if (!cameraStates[0].isValid || !cameraStates[1].isValid || !cameraStates[2].isValid) return;

    float y0 = cameraStates[0].cameraPosition.y;
    float y1 = cameraStates[1].cameraPosition.y;
    float y2 = cameraStates[2].cameraPosition.y;

    input = (y0 + y1 + y2) / 3;
}