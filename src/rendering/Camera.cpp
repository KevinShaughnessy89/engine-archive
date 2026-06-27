#include "Camera.hpp"

#include "CameraConstants.hpp"
#include "collision/ResolvedConstraint.hpp"
#include "collision/shapes/ColliderFactory.hpp"
#include "components/collision/ShapeData.hpp"
#include "components/rendering/CameraState.hpp"
#include "core/Core.hpp"
#include "core/KeyHandling.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"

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

    CameraState& state = Registry.get<CameraState>(Registry.view<CameraState>().front());
    setYaw(glm::radians(xOffset));
    setPitch(glm::radians(yOffset));
    // update Front, Right and Up Vectors using the updated Euler angles
}

Camera::~Camera() {
}

Camera::Camera() {
    // Initial camera location
    firstMouse = true;
    setCameraKeyBindings();
}

void Camera::init() {
    auto cameraEntity = Registry.create();
    Registry.emplace<CameraState>(cameraEntity);
    auto& shapeData = Registry.emplace<ShapeData>(cameraEntity);
    shapeData.data = ColliderFactory::addSphere(Registry, cameraEntity);
    auto& sphereData = std::get<SphereData>(shapeData.data);
    sphereData.radius = 1.5f;
    sphereData.currentCenter = glm::vec3(0, 15, 0);
}

glm::vec3 Camera::getMovementVector(const glm::vec3& freeVector, const glm::vec3& fixedVector) {
    if (cameraMode == CameraMode::FREE) return freeVector;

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
    CameraState& state = Registry.get<CameraState>(Registry.view<CameraState>().front());
    state.deltaCameraPOS +=
        getMovementVector(state.cameraForward,
                          glm::vec3(state.cameraForward.x, 0.0f, state.cameraForward.z)) *
        CameraConstants::cameraSpeed * (float)deltaTime;
}

void Camera::moveBackward(double deltaTime) {
    CameraState& state = Registry.get<CameraState>(Registry.view<CameraState>().front());
    state.deltaCameraPOS -=
        getMovementVector(state.cameraForward,
                          glm::vec3(state.cameraForward.x, 0.0f, state.cameraForward.z)) *
        CameraConstants::cameraSpeed * (float)deltaTime;
}

// doesn't work very well near 90 degrees of pitch
void Camera::moveRight(double deltaTime) {
    CameraState& state = Registry.get<CameraState>(Registry.view<CameraState>().front());
    state.deltaCameraPOS +=
        getMovementVector(
            glm::cross(state.cameraForward, state.cameraUp),
            glm::cross(state.cameraForward, glm::vec3(state.cameraUp.x, 0.0f, state.cameraUp.z))) *
        CameraConstants::cameraSpeed * (float)deltaTime;
}

// doesn't work very well near 90 degrees of pitch
void Camera::moveLeft(double deltaTime) {
    CameraState& state = Registry.get<CameraState>(Registry.view<CameraState>().front());
    state.deltaCameraPOS -=
        getMovementVector(
            glm::cross(state.cameraForward, state.cameraUp),
            glm::cross(state.cameraForward, glm::vec3(state.cameraUp.x, 0.0f, state.cameraUp.z))) *
        CameraConstants::cameraSpeed * (float)deltaTime;
}

float wrapAngle(float angle) {
    const float TWO_PI = glm::two_pi<float>();
    angle = fmod(angle, TWO_PI);
    if (angle < 0.0f) angle += TWO_PI;
    return angle;
}

void Camera::setPitch(float radians) {
    CameraState& state = Registry.get<CameraState>(Registry.view<CameraState>().front());
    float delta = radians * CameraConstants::mouseSensitivity;
    delta = glm::clamp(delta, -glm::radians(CameraConstants::maxPitchRate),
                       glm::radians(CameraConstants::maxPitchRate));
    state.pitch += delta;
    state.pitch = glm::clamp(state.pitch, glm::radians(-89.0f), glm::radians(89.0f));
}

void Camera::setYaw(float radians) {
    CameraState& state = Registry.get<CameraState>(Registry.view<CameraState>().front());
    float delta = -radians * CameraConstants::mouseSensitivity;
    delta = glm::clamp(delta, -CameraConstants::maxYawRate, CameraConstants::maxYawRate);
    state.yaw += delta;
    state.yaw = wrapAngle(state.yaw);
}

// std::unordered_set<std::string> outputHistory_;
// void Camera::DEBUGVARIABLES_CAMERA() {
//     std::string output = "cameraForward: " + glm::to_string(cameraForward) + "\n" +
//                          "cameraPosition: " + glm::to_string(cameraPosition) + "\n";
//     if (outputHistory_.count(output) == 0) {
//         std::cout << output << std::endl;
//         outputHistory_.insert(output);
//     }
// }