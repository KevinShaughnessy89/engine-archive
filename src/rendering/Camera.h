#ifndef _CAMERA
#define _CAMERA

#include "IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include <unordered_set>
#include <functional>
#include <unordered_map>
#include <cmath>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/quaternion.hpp>
#include <glm/gtx/quaternion.hpp>


#define ENABLE_CAMERA_DEBUG_VARIABLES

//using CallbackFunction = void(Camera::*)();

enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

class Camera {
std::unordered_map<int, std::function<void()>> cameraKeyBindings;
    public:
        Camera();
        ~Camera();
        void insertCallbackFunction(int key, void(Camera::*function)());
        void setcameraKeyBindings();
        glm::vec3 cameraPOS;
		glm::vec3 deltaCameraPOS;
        glm::vec3 cameraDirection;
        glm::vec3 cameraLookAt;
        glm::vec3 worldUp;
        glm::mat4 projectionMatrix;
        glm::mat4 viewMatrix;

        float cameraSpeed = 0.05f;
        float heading;
        float pitch;
        float maxHeadingRate = glm::radians(1.0f);
		float maxPitchRate = glm::radians(1.0f);
		float mouseSensitivity = 1.0f;
        AABB cameraAABB;
        void updateCameraAABB();
        AABB getCameraAABB() { return cameraAABB; }
        
		void moveBackward();
        void moveForward();
        void moveLeft();
        void moveRight();

        void setDirection(float x, float y, float z);
        void setCameraFront(float x, float y, float z);
		float getMouseSensitivity() { return mouseSensitivity; }
        float getHeading() { return heading; }
        float getPitch() { return pitch; }
        void setHeading(float radians);
        void setPitch(float radians);
        void setCameraSpeed(float value) { this->cameraSpeed = value; }
        void sendMatricesToShader();
		void setCameraKeyBindings();
        void pollKeyboardEvents();

		void Update();

        void DEBUGVARIABLES_CAMERA();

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