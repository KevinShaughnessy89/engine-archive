#ifndef _CAMERA
#define _CAMERA

#include "IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include <unordered_set>
#include <functional>
#include <unordered_map>
#include <cmath>

#define ENABLE_CAMERA_DEBUG_VARIABLES

//using CallbackFunction = void(Camera::*)();

enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

const float positionTimeStep = 0.1f;
const float velocityTimeStep = 0.05f;
const float ACCELERATION_SPEED = 0.05f; // 
const float ACCELERATION_MAX = 0.6f; //  0.1 far too low 1.0 far too high 0.5 was far too slow 0.8 way too fast
const float linearDamping = 0.01;
const float velocityMax = 0.2f;

class Camera {
std::unordered_map<int, std::function<void()>> cameraKeyBindings;
    public:
        Camera();
        ~Camera();
        void insertCallbackFunction(int key, void(Camera::*function)());
        void setcameraKeyBindings();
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

        AABB cameraAABB;
        void updateCameraAABB();
        AABB getCameraAABB() { return cameraAABB; }
        void moveBackward();
        void moveForward();
        void moveLeft();
        void moveRight();
        glm::vec3 getForwardVector();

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
        void zeroAcceleration();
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

        glm::vec3 getAcceleration() {
            return cameraAcceleration;
        }

        glm::vec3 getVelocity() {
            return cameraVelocity;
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