#ifndef _CAMERA
#define _CAMERA

#include "core/PrecompiledHeader.hpp"
#include "core/KeyObserver.hpp"
#include "core/MouseObserver.hpp"

class KeyHandling;
class Terrain;
struct Ray;
struct CollisionResult;
class Triangle;
class Sphere;

enum CameraMode {
    FREE,
    FIXED
};

class CameraManager : public KeyObserver, public MouseObserver {
std::unordered_map<int, std::function<void(float)>> cameraKeyBindings;
    public:
        CameraManager();
        ~CameraManager();
        Sphere* cameraSphere;
        Sphere* getSphere() { return cameraSphere; }
        bool wasGrounded;
        float verticalVelocity;
        float terminalVelocity;
        float gravity;
        void insertCallbackFunction(int key, void(CameraManager::*function)(float));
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
        bool isGrounded;
        float yaw;
        float pitch;
        float maxYawRate;
		float maxPitchRate;
        float terrainHeight;
        float MAX_STEP_SIZE = 0.5;
        const float headHeight = 1.f;
        float getHeadHeight() { return headHeight; }
        int cameraMode = FIXED;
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
        glm::quat getOrientation() {return orientation; }
        float getRadius() { return sphereRadius; }
		float getMouseSenawsitivity() { return mouseSensitivity; }
        float getYaw() { return yaw; }
        float getPitch() { return pitch; }
        void setMaxYawRate(float value) { this->maxYawRate = glm::radians(value);}
        void setMaxPitchRate(float value) { this->maxPitchRate = glm::radians(value);}
        void setCameraPOS(float x, float y, float z) { this->cameraPosition = glm::vec3(x,y,z); }
        void setYaw(float radians);
        void setPitch(float radians);
        void setCameraFront(float x, float y, float z);
        void setCameraSpeed(float value) { this->cameraSpeed = value; }
        void setDirection(float x, float y, float z);
		void setCameraKeyBindings();
        void init();
		void Update(float deltaTime);

        void DEBUGVARIABLES_CAMERA();

        glm::mat4 getViewMatrix();
        glm::vec3 getCameraForward();
    private:

        
};

#endif