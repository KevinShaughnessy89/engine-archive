#pragma once

#include "CameraConstants.hpp"
#include "CameraMode.hpp"
#include "core/KeyObserver.hpp"
#include "core/MouseObserver.hpp"
#include "core/PrecompiledHeader.hpp"

class KeyHandling;

class CameraKeyBinder : public KeyObserver, public MouseObserver {
    std::unordered_map<int, std::function<void(double)>> cameraKeyBindings;

   public:
    CameraKeyBinder();
    ~CameraKeyBinder();

    void insertCallbackFunction(int key, void (CameraKeyBinder::*function)(double));
    void setcameraKeyBindings();
    void onKeyEvent(int key, int scancode, int action, int mods) override;
    void onContinuousInput(double deltaTime, const KeyHandling& keyHandler) override;
    void mouseCursorEvent(double xPosIn, double yposIn);
    void moveBackward(double deltaTime);
    void moveForward(double deltaTime);
    void moveLeft(double deltaTime);
    void moveRight(double deltaTime);
    void setYaw(float radians);
    void setPitch(float radians);
    glm::vec3 getMovementVector(const glm::vec3& freeVector, const glm::vec3& fixedVector);
    void toggleFreelook(double deltaTime);
    glm::vec3 lastValidMovementDirection;
    bool firstMouse;
    void setMaxYawRate(float value) { CameraConstants::maxYawRate = glm::radians(value); }
    void setMaxPitchRate(float value) { CameraConstants::maxPitchRate = glm::radians(value); }
    void setCameraKeyBindings();

    void DEBUGVARIABLES_CAMERA();

   private:
};