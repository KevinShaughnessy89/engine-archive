#include "CameraManager.hpp"

#include "ShaderProgram.hpp"
#include "collision/ContactResolver.hpp"
#include "collision/shapes/Ray.hpp"
#include "collision/shapes/Sphere.hpp"
#include "collision/shapes/Triangle.hpp"
#include "core/Core.hpp"
#include "core/EventManager.hpp"
#include "core/KeyHandling.hpp"
#include "environment/Terrain.hpp"
#include "rendering/DisplayManager.hpp"

const glm::vec3 WORLD_RIGHT_AXIS = glm::vec3(1.0f, 0.0f, 0.0f);
const glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
const glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, 1.0f);

void CameraManager::toggleFreelook(float deltaTime) {
    if (cameraMode == CameraMode::FIXED) {
        cameraMode = CameraMode::FREE;
        std::cout << "cameraMode " << "CameraMode::FREE" << std::endl;
    } else {
        std::cout << "cameraMode " << "CameraMode::FIXED" << std::endl;
        cameraMode = CameraMode::FIXED;
    }
}

void CameraManager::insertCallbackFunction(int key, void (CameraManager::*function)(float)) {
    cameraKeyBindings.emplace(key,
                              [this, function](float deltaTime) { (this->*function)(deltaTime); });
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
        lastX = xpos;
        lastY = ypos;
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

CameraManager::~CameraManager() {
}

CameraManager::CameraManager() {
    workerThread = std::thread(&CameraManager::processUpdateQueue, this);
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

    // Calculate new orientation
    glm::quat pitchQuat = glm::angleAxis(updateMsg.pitch, updateMsg.cameraRight);
    glm::quat yawQuat = glm::angleAxis(updateMsg.yaw, WORLD_UP_AXIS);

    updateMsg.orientation = pitchQuat * yawQuat;
    updateMsg.orientation = glm::normalize(updateMsg.orientation);

    updateMsg.cameraForward = glm::rotate(updateMsg.orientation, updateMsg.cameraForward);
    updateMsg.cameraRight = glm::cross(updateMsg.cameraForward, WORLD_UP_AXIS);
    updateMsg.cameraUp = glm::cross(updateMsg.cameraRight, updateMsg.cameraForward);

    if (updateMsg.mode == CameraMode::FIXED) {
        if (!updateMsg.isGrounded) {
            updateMsg.wasGrounded = false;
            updateMsg.verticalVelocity += gravity * (deltaTime / 10);
            updateMsg.verticalVelocity =
                std::clamp(updateMsg.verticalVelocity, 0.0f, terminalVelocity);
            updateMsg.updatedCameraPosition.y =
                updateMsg.originalCameraPosition.y + updateMsg.verticalVelocity * (deltaTime / 10);
            updateMsg.cameraTarget.y += updateMsg.verticalVelocity * (deltaTime / 10);
        }

        if (updateMsg.isGrounded && !updateMsg.wasGrounded) {
            updateMsg.verticalVelocity = 0.0f;
            updateMsg.updatedCameraPosition = updateMsg.originalCameraPosition;
            updateMsg.cameraTarget = updateMsg.originalCameraPosition;
            updateMsg.wasGrounded = true;
        }

        if (updateMsg.isGrounded && updateMsg.wasGrounded) {
            updateMsg.cameraTarget = updateMsg.originalCameraPosition + deltaCameraPOS;
            updateMsg.cameraTarget.y = terrainHeight + headHeight;

            if (glm::length(updateMsg.cameraTarget - updateMsg.originalCameraPosition) >
                stopThreshold) {
                updateMsg.updatedCameraPosition =
                    glm::mix(updateMsg.originalCameraPosition, updateMsg.cameraTarget, lerpFactor);
            } else {
                updateMsg.updatedCameraPosition = updateMsg.originalCameraPosition;
            }
        }
    } else {
        updateMsg.updatedCameraPosition = updateMsg.originalCameraPosition + deltaCameraPOS;
    }

    updateMsg.cameraLookAt = updateMsg.updatedCameraPosition + updateMsg.cameraForward;

    // Apply damping to the message values
    updateMsg.yaw *= 0.75f;
    updateMsg.pitch *= 0.75f;
    deltaCameraPOS = deltaCameraPOS * 0.75f;

    // std::cout << "update sent: " << glfwGetTime() << std::endl;

    requestUpdate(updateMsg);

    // DEBUGVARIABLES_CAMERA();
}

void CameraManager::processUpdateQueue() {
    while (true) {
        {
            std::unique_lock<std::mutex> lock(taskMutex);

            taskCV.wait(lock, [this]() { return !updateQueue.noCompleted(); });

            auto now = Clock::now();

            double timeSinceLastUpdate = glfwGetTime() - lastUpdateTime;

            if (timeSinceLastUpdate < MIN_UPDATE_INTERVAL) {
                // Too soon - wait for the remaining time
                double remainingWait = MIN_UPDATE_INTERVAL - timeSinceLastUpdate;
                auto wakeTime = now + std::chrono::duration<double>(remainingWait);

                // Wait until it's time, but also wake up if new tasks arrive
                taskCV.wait_until(lock, wakeTime);
            }

            // Process the most recent task (discard older ones if backed up)
            CameraUpdateMessage message;
            while (!updateQueue.noCompleted()) {
                bool success = getCompletedUpdate(message);

                // If there are more tasks, skip older ones
                if (success && !updateQueue.noCompleted()) {
                    std::cout << "Skipping stale camera task\n";
                    continue;
                }
            }

            processCompletedCollision(message);
        }
    }
}
void CameraManager::processCompletedCollision(CameraUpdateMessage newUpdate) {
    if (newUpdate.isComplete == true) {
        // std::cout << "update arrived: " << glfwGetTime() << std::endl;
        lastUpdateTime = currentUpdateTime;
        currentUpdateTime = newUpdate.logicalTime;

        CameraState newState;

        // Position and movement
        newState.cameraPosition = newUpdate.updatedCameraPosition;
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

        previousState = previousState.isValid ? currentState : newState;
        setCurrentState(newState);
    }
}

void CameraManager::setCurrentState(CameraState state) {
    // Position and movement
    cameraPosition = state.cameraPosition;
    cameraVelocity = state.cameraVelocity;
    cameraAcceleration = state.cameraAcceleration;

    // Orientation vectors
    cameraForward = state.cameraForward;
    cameraRight = state.cameraRight;
    cameraUp = state.cameraUp;
    cameraTarget = state.cameraTarget;
    cameraLookAt = state.cameraLookAt;

    // Rotation
    orientation = state.orientation;
    yaw = state.yaw;
    pitch = state.pitch;

    // Physics state
    wasGrounded = state.wasGrounded;
    isGrounded = state.isGrounded;
    verticalVelocity = state.verticalVelocity;

    // Special positions
    cameraBarycentricPosition = state.cameraBarycentricPosition;

    // Update current state
    currentState = state;
    currentState.isValid = true;
}

void CameraManager::setTerrainHeight(float newHeight) {
    terrainHeight = newHeight;
}

void CameraManager::moveForward(float deltaTime) {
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

    deltaCameraPOS += movementVector * cameraSpeed * deltaTime;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

void CameraManager::moveBackward(float deltaTime) {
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

    deltaCameraPOS -= movementVector * cameraSpeed * deltaTime * 1.0f;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

// doesn't work very well near 90 degrees of pitch
void CameraManager::moveRight(float deltaTime) {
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

    deltaCameraPOS += movementVector * cameraSpeed * deltaTime;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
        lastValidMovementDirection = movementVector;
    }
}

// doesn't work very well near 90 degrees of pitch
void CameraManager::moveLeft(float deltaTime) {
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

    deltaCameraPOS -= movementVector * cameraSpeed * deltaTime;

    if (cameraMode == CameraMode::FIXED && glm::length(movementVector) > 0.001f) {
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

glm::mat4 CameraManager::getViewMatrix(float currentTime) {
    bool toggleDebug = false;  // Set to false to disable debug output

    // Early return if state is invalid
    if (!previousState.isValid || !currentState.isValid) {
        if (toggleDebug) {
            std::cout << "Invalid state: previousState.isValid=" << previousState.isValid
                      << ", currentState.isValid=" << currentState.isValid << std::endl;
        }
        return viewMatrix;
    }

    if (glm::length(currentState.cameraPosition - previousState.cameraPosition) < 1e-5 &&
        glm::length(currentState.cameraLookAt - previousState.cameraLookAt) < 1e-5) {
        return glm::lookAt(currentState.cameraPosition, currentState.cameraLookAt, WORLD_UP_AXIS);
    }

    // Compute alpha [0,1] between updates
    std::cout << "currentTime: " << currentTime << std::endl;
    std::cout << "lastUpdateDate: " << lastUpdateTime << std::endl;
    std::cout << "currentUpdaetTime: " << currentUpdateTime << std::endl;

    double alpha = (currentTime - lastUpdateTime) / (currentUpdateTime - lastUpdateTime);
    std::cout << "Computed alpha (clamped): " << alpha << std::endl;
    alpha = std::clamp(alpha, 0.0, 1.0);
    // Interpolate position linearly
    glm::vec3 lerpPosition =
        glm::mix(previousState.cameraPosition, currentState.cameraPosition, (float)alpha);

    // Interpolate rotation spherically
    glm::vec3 lerpLookAt =
        glm::mix(previousState.cameraLookAt, currentState.cameraLookAt, (float)alpha);

    glm::mat4 result = glm::lookAt(lerpPosition, lerpLookAt, WORLD_UP_AXIS);

    if (toggleDebug) {
        std::cout << "Computed alpha (clamped): " << alpha << std::endl;

        std::cout << "previousState.cameraPosition: "
                  << glm::to_string(previousState.cameraPosition) << std::endl;
        std::cout << "currentState.cameraPosition: " << glm::to_string(currentState.cameraPosition)
                  << std::endl;
        std::cout << "lerpPosition: " << glm::to_string(lerpPosition) << std::endl;

        std::cout << "previousState.cameraLookAt: " << glm::to_string(previousState.cameraLookAt)
                  << std::endl;
        std::cout << "currentState.cameraLookAt: " << glm::to_string(currentState.cameraLookAt)
                  << std::endl;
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