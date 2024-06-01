#ifndef _CAMERA
#define _CAMERA

#include "IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include <unordered_set>
#include <functional>
#include <unordered_map>

#define ENABLE_CAMERA_DEBUG_VARIABLES

//using CallbackFunction = void(Camera::*)();

enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

const float ACCELERATION_SPEED = 0.00002f;
const float ACCELERATION_MAX = 0.001f;

class Camera {
std::unordered_map<int, std::function<void()>> cameraKeyBindings;
    public:
        Camera();
        ~Camera();
        void insertCallbackFunction(int key, void(Camera::*function)());
        void setcameraKeyBindings();
        void Tick();
        glm::vec3 cameraPOS;
        glm::vec3 cameraTarget;
        glm::vec3 cameraDirection;
        glm::vec3 cameraRight;
        glm::vec3 worldUp;
        glm::vec3 cameraFront;
        glm::vec3 cameraUp;
        glm::mat4 projectionMatrix;
        glm::mat4 viewMatrix;

        glm::vec3 cameraVelocity;
        glm::vec3 cameraAcceleration;

        float lastFrameTime = 0;
        void setLastFrameTime(float duration) { lastFrameTime = duration; }
        
        float cameraSpeed;
        float yaw;
        float pitch;
        float mouseSensitivity;
        float linearDamping;

        AABB cameraAABB;
        void updateCameraAABB();
        AABB getCameraAABB() { return cameraAABB; }
        void linearAccelerationUp();
        void linearAccelerationDown();
        void linearAccelerationRight();
        void linearAccelerationLeft();

        void setDirection(float x, float y, float z);
        void setCameraFront(float x, float y, float z);
        void setCameraUp();
        float getYaw() { return yaw; }
        float getPitch() { return pitch; }
        void setYaw(float value);
        void setPitch(float value);
        void setAcceleration(glm::vec3 value) { cameraAcceleration = value; }
        void setCameraSpeed(float value) { this->cameraSpeed = value; }
        void sendMatricesToShader();
        void zeroAcceleration(Direction diretion);
        //void linearAcceleration(Direction direction);
        void pollKeyboardEvents();
        void recalculateViewMatrix();
        void updateMovementVectors();
        void updateOrientationVectors();



        void DEBUGVARIABLES_CAMERA();

        float getMouseSensitivity() {
            return mouseSensitivity;
        }

        glm::mat4 getViewMatrix() {
            return viewMatrix;
        }

        glm::mat4 getProjectionMatrix() {
            return projectionMatrix;
        }

        glm::vec3 getCameraPOS() {
            return cameraPOS;
        }

        int getViewLoc() {
            GLint prog = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
            return glGetUniformLocation(prog, "view");
        }

        int getProjectionLoc() {
            GLint prog = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
            return glGetUniformLocation(prog, "projection");
        }

    private:
 

        
};

static Camera CameraManager;

#endif