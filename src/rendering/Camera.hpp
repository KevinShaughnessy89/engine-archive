#pragma once

#include "CameraManagerStructs.hpp"
#include "collision/KinematicResolver.hpp"
#include "core/KeyObserver.hpp"
#include "core/MouseObserver.hpp"
#include "core/PrecompiledHeader.hpp"

class KeyHandling;
class FixedRateClock;
class Terrain;
class Ray;
class Triangle;
class Sphere;

class Camera : public KeyObserver, public MouseObserver {
    std::unordered_map<int, std::function<void(double)>> cameraKeyBindings;

   public:
    Camera();
    ~Camera();

    KinematicResolver kinematicResolver;
    float maxYawRate;
    float maxPitchRate;
    CameraMode cameraMode;

    void insertCallbackFunction(int key, void (Camera::*function)(double));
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
    void smoothYTransition(float& input);
    glm::vec3 lastValidMovementDirection;
    bool firstMouse;
    void setMaxYawRate(float value) { this->maxYawRate = glm::radians(value); }
    void setMaxPitchRate(float value) { this->maxPitchRate = glm::radians(value); }
    void setCameraKeyBindings();
    void init();
    void Update(double currentTime);

    void DEBUGVARIABLES_CAMERA();

   private:
};