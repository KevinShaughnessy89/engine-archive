#include "Camera.hpp"

#include "CameraController.hpp"
#include "collision/ResolvedConstraint.hpp"
#include "collision/shapes/ColliderFactory.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "core/KeyHandling.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "imgui.h"

void CameraKeyBinder::toggleFreelook() {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);
    state.modeChangedFlag = true;

    if (state.cameraMode == CameraMode::FIXED) {
        state.cameraMode = CameraMode::FREE;
        std::cout << "cameraMode " << "CameraMode::FREE" << std::endl;
    } else {
        std::cout << "cameraMode " << "CameraMode::FIXED" << std::endl;
        state.cameraMode = CameraMode::FIXED;
    }
}

void CameraKeyBinder::insertCallbackFunction(int key, void (CameraKeyBinder::*function)(double)) {
    cameraKeyBindings.emplace(key,
                              [this, function](double deltaTime) { (this->*function)(deltaTime); });
}

void CameraKeyBinder::setCameraKeyBindings() {
    insertCallbackFunction(GLFW_KEY_W, &CameraKeyBinder::moveForward);
    insertCallbackFunction(GLFW_KEY_A, &CameraKeyBinder::moveLeft);
    insertCallbackFunction(GLFW_KEY_S, &CameraKeyBinder::moveBackward);
    insertCallbackFunction(GLFW_KEY_D, &CameraKeyBinder::moveRight);
}

void CameraKeyBinder::onKeyEvent(int key, int scancode, int action, int mods) {
    if (key == GLFW_KEY_F && action == GLFW_PRESS) {
        toggleFreelook();
    }
}

void CameraKeyBinder::onContinuousInput(double deltaTime, const KeyHandling& keyHandler) {
    for (const auto& [key, func] : cameraKeyBindings) {
        if (keyHandler.isKeyPressed(key)) {
            func(deltaTime);
        }
    }
}

double lastX = Config::SCREEN_HEIGHT / 2.0;
double lastY = Config::SCREEN_WIDTH / 2.0;
void CameraKeyBinder::mouseCursorEvent(double xposIn, double yposIn) {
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

    if (ImGui::GetIO().WantCaptureMouse) return;

    // float newYaw = yaw + glm::radians(xOffset);
    // std::cout << "xOffset: " << xOffset << " radians: " << glm::radians(xOffset)
    //           << " newYaw: " << newYaw << std::endl;

    setYaw(glm::radians(xOffset));
    setPitch(glm::radians(yOffset));
    // update Front, Right and Up Vectors using the updated Euler angles
}

CameraKeyBinder::~CameraKeyBinder() {
}

CameraKeyBinder::CameraKeyBinder() {
    // Initial camera location
    firstMouse = true;
    setCameraKeyBindings();
}

glm::vec3 CameraKeyBinder::getMovementVector(const glm::vec3& freeVector,
                                             const glm::vec3& fixedVector) {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);

    if (state.cameraMode == CameraMode::FREE) return freeVector;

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

void CameraKeyBinder::moveForward(double deltaTime) {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);
    state.deltaCameraPOS +=
        getMovementVector(state.cameraForward,
                          glm::vec3(state.cameraForward.x, 0.0f, state.cameraForward.z)) *
        state.cameraSpeed * (float)deltaTime;
}

void CameraKeyBinder::moveBackward(double deltaTime) {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);
    state.deltaCameraPOS -=
        getMovementVector(state.cameraForward,
                          glm::vec3(state.cameraForward.x, 0.0f, state.cameraForward.z)) *
        state.cameraSpeed * (float)deltaTime;
}

// doesn't work very well near 90 degrees of pitch
void CameraKeyBinder::moveRight(double deltaTime) {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);
    state.deltaCameraPOS +=
        getMovementVector(
            glm::cross(state.cameraForward, state.cameraUp),
            glm::cross(state.cameraForward, glm::vec3(state.cameraUp.x, 0.0f, state.cameraUp.z))) *
        state.cameraSpeed * (float)deltaTime;
}

// doesn't work very well near 90 degrees of pitch
void CameraKeyBinder::moveLeft(double deltaTime) {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);
    state.deltaCameraPOS -=
        getMovementVector(
            glm::cross(state.cameraForward, state.cameraUp),
            glm::cross(state.cameraForward, glm::vec3(state.cameraUp.x, 0.0f, state.cameraUp.z))) *
        state.cameraSpeed * (float)deltaTime;
}

float wrapAngle(float angle) {
    const float TWO_PI = glm::two_pi<float>();
    angle = fmod(angle, TWO_PI);
    if (angle < 0.0f) angle += TWO_PI;
    return angle;
}

void CameraKeyBinder::setPitch(float radians) {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);
    float delta = radians * CameraConstants::mouseSensitivity;
    delta = glm::clamp(delta, -glm::radians(CameraConstants::maxPitchRate),
                       glm::radians(CameraConstants::maxPitchRate));
    state.pitch += delta;
    state.pitch = glm::clamp(state.pitch, glm::radians(-89.0f), glm::radians(89.0f));
}

void CameraKeyBinder::setYaw(float radians) {
    auto& state = CameraController::getCameraState(CameraController::activeCamera);
    float delta = -radians * CameraConstants::mouseSensitivity;
    delta = glm::clamp(delta, -CameraConstants::maxYawRate, CameraConstants::maxYawRate);
    state.yaw += delta;
    state.yaw = wrapAngle(state.yaw);
}

// std::unordered_set<std::string> outputHistory_;
// void CameraKeyBinder::DEBUGVARIABLES_CAMERA() {
//     std::string output = "cameraForward: " + glm::to_string(cameraForward) + "\n" +
//                          "cameraPosition: " + glm::to_string(cameraPosition) + "\n";
//     if (outputHistory_.count(output) == 0) {
//         std::cout << output << std::endl;
//         outputHistory_.insert(output);
//     }
// }