#include "core/PrecompiledHeader.hpp"
#include "Camera.hpp"

#include "ShaderProgram.hpp"
#include "core/Core.hpp"
#include "core/EventManager.hpp"
#include "core/FixedRateClock.hpp"
#include "core/Game.hpp"
#include "core/KeyHandling.hpp"
#include "rendering/DisplayManager.hpp"
#include "collision/ContactManifold.hpp"

glm::vec3 WORLD_UP_AXIS = glm::vec3(0.0f, 1.0f, 0.0f);
glm::vec3 WORLD_FORWARD_AXIS = glm::vec3(0.0f, 0.0f, -1.0f);
glm::vec3 WORLD_RIGHT_AXIS = glm::cross(WORLD_FORWARD_AXIS, WORLD_UP_AXIS);

void Camera::toggleFreelook(double deltaTime) {
    if (cameraMode == CameraMode::FIXED) {
        cameraMode = CameraMode::FREE;
        std::cout << "cameraMode " << "CameraMode::FREE" << std::endl;
    } else {
        std::cout << "cameraMode " << "CameraMode::FIXED" << std::endl;
        cameraMode = CameraMode::FIXED;
    }
}

void Camera::insertCallbackFunction(int key, void (Camera::*function)(double)) {
    cameraKeyBindings.emplace(key,
                              [this, function](double deltaTime) { (this->*function)(deltaTime); });
}

void Camera::setCameraKeyBindings() {
    insertCallbackFunction(GLFW_KEY_W, &Camera::moveForward);
    insertCallbackFunction(GLFW_KEY_A, &Camera::moveLeft);
    insertCallbackFunction(GLFW_KEY_S, &Camera::moveBackward);
    insertCallbackFunction(GLFW_KEY_D, &Camera::moveRight);
    insertCallbackFunction(GLFW_KEY_F, &Camera::toggleFreelook);
}

void Camera::onKeyEvent(int key, int scancode, int action, int mods) {
    // cameraKeyBindings[key]();
    // Update();
}

void Camera::onContinuousInput(double deltaTime, const KeyHandling& keyHandler) {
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

Camera::~Camera() {
}

Camera::Camera() {
    cameraPosition = glm::vec3(0.0f, 30.0f, 0.0f);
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
    headHeight = 0.05f;
    isGrounded = false;
    terminalVelocity = -24.0f;
    gravity = -3.0f;
    verticalVelocity = 0.0f;
    sphereRadius = 1.5f;
    setCameraKeyBindings();
    cameraSphere = new Sphere(
        {cameraPosition.x, cameraPosition.y + sphereRadius / 2.f, cameraPosition.z}, sphereRadius);
}

void Camera::init() {
}

void Camera::Update(double deltaTime) {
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
            verticalVelocity = std::clamp(verticalVelocity, terminalVelocity, 0.0f);
            cameraPosition.y += verticalVelocity * (deltaTime / 10);
            cameraTarget.y += verticalVelocity * (deltaTime / 10);
        }

        if (isGrounded && !wasGrounded) {
            verticalVelocity = 0.0f;
            cameraPosition = cameraPosition;
            cameraPosition.y += headHeight;
            cameraTarget = cameraPosition;
            wasGrounded = true;
        }

        if (isGrounded && wasGrounded) {
            cameraTarget = cameraPosition + deltaCameraPOS;
            cameraTarget.y = cameraPosition.y; // don't remember why I have to do this, possibly to prevent free floating movement
            glm::vec3 desiredCameraVelocity = (cameraTarget - previousPosition) / static_cast<float>(deltaTime);

            ResolvedConstraint resolvedConstraint = Physics.resolveKinematicMove(cameraTarget, desiredCameraVelocity, cameraSphere);

            // Handle special case of no intersections. The returned position and velocity from Physics is junk on this branch
            if (resolvedConstraint.isGrounded == false && (resolvedMotion.position == glm::vec3(std::numeric_limits<float>::infinity()) || 
                resolvedMotion.velocity == glm::vec3(std::numeric_limits<float>::infinity()))) {
                    isGrounded = false;
            } else if (resolvedConstraint.isGrounded == false) {
                assert(resolvedMotion.position != glm::vec3(std::numeric_limits<float>::infinity()) && 
                resolvedMotion.velocity != glm::vec3(std::numeric_limits<float>::infinity()));
                
                isGrounded = false;
                cameraVelocity = resolvedConstraint.velocity;
                cameraPosition = resolvedConstraint.position;
            } else {
                // There is an intersection, resolve motion
                assert(resolvedMotion.position != glm::vec3(std::numeric_limits<float>::infinity()) && 
                resolvedMotion.velocity != glm::vec3(std::numeric_limits<float>::infinity()));

                glm::vec3 diff = resolvedConstraint.position - cameraPosition;

                if (glm::dot(diff, diff) > stopThreshold * stopThreshold) {
                    float alpha = 1.0f - std::exp(-lerpFactor * deltaTime);
                    cameraPosition += diff * alpha;
                } else {
                    cameraPosition = resolvedConstraint.position;
                }

                cameraVelocity = resolvedConstraint.velocity;
                isGrounded = resolvedConstraint.isGrounded;
            }
        }
    } else if (cameraMode == CameraMode::FREE) {          
        cameraPosition = cameraPosition + deltaCameraPOS;

    }

    cameraLookAt = cameraPosition + cameraForward;
    previousPosition = cameraPosition;

    cameraSphere->update(
        glm::vec3(cameraPosition.x, cameraPosition.y + sphereRadius / 2.f, cameraPosition.z));

    deltaCameraPOS = glm::vec3(0.0f);

     //DEBUGVARIABLES_CAMERA();
}

glm::vec3 Camera::getMovementVector(const glm::vec3& freeVector, const glm::vec3& fixedVector) {
    if (cameraMode == CameraMode::FREE)
        return freeVector;

    // FIXED mode: flatten and normalize, fall back to last valid direction
    glm::vec3 mv = fixedVector;
    if (glm::length(mv) > 0.001f) {
        mv = glm::normalize(mv);
        lastValidMovementDirection = mv;
    } else {
        mv = lastValidMovementDirection;
    }
    return mv;
}

void Camera::moveForward(double deltaTime) {
    deltaCameraPOS += getMovementVector(
        cameraForward,
        glm::vec3(cameraForward.x, 0.0f, cameraForward.z)
    ) * cameraSpeed * (float)deltaTime;
}

void Camera::moveBackward(double deltaTime) {
    deltaCameraPOS -= getMovementVector(
        cameraForward,
        glm::vec3(cameraForward.x, 0.0f, cameraForward.z)
    ) * cameraSpeed * (float)deltaTime;
}

// doesn't work very well near 90 degrees of pitch
void Camera::moveRight(double deltaTime) {
    deltaCameraPOS += getMovementVector(
        glm::cross(cameraForward, cameraUp),
        glm::cross(cameraForward, glm::vec3(cameraUp.x, 0.0f, cameraUp.z))
    ) * cameraSpeed * (float)deltaTime;
}

// doesn't work very well near 90 degrees of pitch
void Camera::moveLeft(double deltaTime) {
    deltaCameraPOS -= getMovementVector(
        glm::cross(cameraForward, cameraUp),
        glm::cross(cameraForward, glm::vec3(cameraUp.x, 0.0f, cameraUp.z))
    ) * cameraSpeed * (float)deltaTime;
}
float wrapAngle(float angle) {
    const float TWO_PI = glm::two_pi<float>();
    angle = fmod(angle, TWO_PI);
    if (angle < 0.0f) angle += TWO_PI;
    return angle;
}

void Camera::setPitch(float radians) {
    float delta = radians * mouseSensitivity;
    delta = glm::clamp(delta, -glm::radians(maxPitchRate), glm::radians(maxPitchRate));
    pitch += delta;
    pitch = glm::clamp(pitch, glm::radians(-89.0f), glm::radians(89.0f));
}

void Camera::setYaw(float radians) {
    float delta = -radians * mouseSensitivity;
    delta = glm::clamp(delta, -maxYawRate, maxYawRate);
    yaw += delta;

    yaw = wrapAngle(yaw);
}

glm::mat4 Camera::getViewMatrix(double currentTime) {
    return glm::lookAtRH(cameraPosition, cameraPosition + cameraForward, WORLD_UP_AXIS);
}

glm::vec3 Camera::getCameraForward() {
    return cameraForward;
}

void Camera::setGroundedStatus(bool collisionDetected) {
    isGrounded = collisionDetected;
}

std::unordered_set<std::string> outputHistory_;
void Camera::DEBUGVARIABLES_CAMERA() {
    std::string output = "cameraForward: " + glm::to_string(cameraForward) + "\n" +
                         "cameraPosition: " + glm::to_string(cameraPosition) + "\n";
    if (outputHistory_.count(output) == 0) {
        std::cout << output << std::endl;
        outputHistory_.insert(output);
    }
}