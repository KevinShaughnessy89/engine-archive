#ifndef _CAMERA
#define _CAMERA

#include <condition_variable>
#include <thread>

#include "core/KeyObserver.hpp"
#include "core/MouseObserver.hpp"
#include "core/PrecompiledHeader.hpp"
#include "rendering/CameraManagerStructs.hpp"
#include "rendering/CameraUpdateMessage.hpp"
#include "rendering/UpdateQueue.hpp"

class KeyHandling;
class Terrain;
struct Ray;
struct CollisionResult;
class Triangle;
class Sphere;

using Clock = std::chrono::high_resolution_clock;
using Duration = std::chrono::duration<double>;  // double = seconds with fractional part

class CameraManager : public KeyObserver, public MouseObserver {
    std::unordered_map<int, std::function<void(float)>> cameraKeyBindings;

   public:
    CameraManager();
    ~CameraManager();
    std::thread workerThread;
    std::mutex taskMutex;
    std::condition_variable taskCV;

    static constexpr double MIN_UPDATE_INTERVAL = 1.0 / 60.0;  // 16.67ms minimum between updates
    static constexpr double MAX_PROCESSING_TIME = 0.010;       // 10ms max processing time

    double currentTime = 0.0;
    double accumulator = 0.0;
    double currentUpdateTime = 0.0;
    double lastUpdateTime = 0.0;

    Sphere* cameraSphere;
    CameraState currentState;
    CameraState previousState;
    UpdateQueue<CameraUpdateMessage> updateQueue;
    Sphere* getSphere() { return cameraSphere; }
    void notifyCompletedUpdate() { taskCV.notify_one(); }
    bool wasGrounded;
    float verticalVelocity;
    float terminalVelocity;
    float gravity;
    void insertCallbackFunction(int key, void (CameraManager::*function)(float));
    void setcameraKeyBindings();
    void setTerrainHeight(float distanceToGround);
    void setGroundedStatus(bool collisionDetected);
    glm::vec3 cameraPosition;
    glm::vec3 cameraVelocity;
    glm::vec3 cameraAcceleration;
    glm::vec3 cameraBarycentricPosition;
    glm::vec3 deltaCameraPOS;
    glm::vec3 cameraForward;
    glm::vec3 cameraRight;
    glm::vec3 cameraUp;
    glm::vec3 cameraTarget;
    glm::vec3 cameraLookAt;
    glm::mat4 viewMatrix;
    glm::quat orientation;
    glm::vec3 previousPosition = glm::vec3(0.f);
    bool isGrounded;
    float yaw;
    float pitch;
    float maxYawRate;
    float maxPitchRate;
    float terrainHeight;
    float MAX_STEP_SIZE = 0.5;
    const float headHeight = 1.23f;
    float getHeadHeight() { return headHeight; }
    CameraMode cameraMode = CameraMode::FIXED;
    float cameraSpeed = 0.05f;
    float mouseSensitivity = 0.1f;
    void onKeyEvent(int key, int scancode, int action, int mods) override;
    void onContinuousInput(float deltaTime, const KeyHandling& keyHandler) override;
    void mouseCursorEvent(double xPosIn, double yposIn);
    void moveBackward(float deltaTime);
    void moveForward(float deltaTime);
    void moveLeft(float deltaTime);
    void moveRight(float deltaTime);
    void toggleFreelook(float deltaTime);
    glm::vec3 lastValidMovementDirection;
    bool firstMouse;
    float sphereRadius;
    glm::vec3 getCameraPosition() const { return cameraPosition; }
    glm::vec3 getcameraTarget() { return cameraTarget; }
    glm::vec3 getCameraUp() { return cameraUp; }
    glm::quat getOrientation() { return orientation; }
    glm::vec3 getCameraVelocity() { return cameraVelocity; }
    float getRadius() { return sphereRadius; }
    float getMouseSenawsitivity() { return mouseSensitivity; }
    float getYaw() { return yaw; }
    float getPitch() { return pitch; }
    void setMaxYawRate(float value) { this->maxYawRate = glm::radians(value); }
    void setMaxPitchRate(float value) { this->maxPitchRate = glm::radians(value); }
    void setCameraPOS(float x, float y, float z) { this->cameraPosition = glm::vec3(x, y, z); }
    void setYaw(float radians);
    void setPitch(float radians);
    void setCameraFront(float x, float y, float z);
    void setCameraSpeed(float value) { this->cameraSpeed = value; }
    void setDirection(float x, float y, float z);
    void setCameraKeyBindings();
    void init();
    void Update(float currentTime);
    void setCurrentState(CameraState state);
    void processCompletedCollision(CameraUpdateMessage newUpdate);

    void DEBUGVARIABLES_CAMERA();

    glm::mat4 getViewMatrix(float currentTime);
    glm::vec3 getCameraForward();
    void processUpdateQueue();

    void requestUpdate(CameraUpdateMessage message) { updateQueue.requestUpdate(message); }

    bool getPendingUpdate(CameraUpdateMessage& message) {
        return updateQueue.getPendingUpdate(message);
    }

    void submitCompletedUpdate(CameraUpdateMessage message) {
        updateQueue.submitCompletedUpdate(message);
        taskCV.notify_one();
    }

    bool getCompletedUpdate(CameraUpdateMessage& message) {
        return updateQueue.getCompletedUpdate(message);
    }

   private:
};

#endif