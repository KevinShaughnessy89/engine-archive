#ifndef _CAMERA
#define _CAMERA

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/KeyHandling.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"

#define ENABLE_CAMERA_DEBUG_VARIABLES

//using CallbackFunction = void(Camera::*)();

enum Direction {
    UP,
    DOWN,
    LEFT,
    RIGHT
};

enum CameraMode {
    FREE,
    FIXED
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
        int cameraMode = FIXED;

        float cameraSpeed = 0.05f;
        float yaw;
        float pitch;
        float maxyawRate;
		float maxPitchRate;
		float mouseSensitivity = 1.0f;
        AABB cameraAABB;
        void updateCameraAABB();
        AABB getCameraAABB() { return cameraAABB; }
        
		void moveBackward();
        void moveForward();
        void moveLeft();
        void moveRight();

        void setDirection(float x, float y, float z);
        glm::vec3 getDirection() { return cameraDirection; }
        glm::vec3 getPosition() { return cameraPOS; }
        glm::vec3 getCameraLookAt() { return cameraLookAt; }
        void setCameraFront(float x, float y, float z);
		float getMouseSenawsitivity() { return mouseSensitivity; }
        float getYaw() { return yaw; }
        float getPitch() { return pitch; }
        void setYaw(float radians);
        void setPitch(float radians);
        void setCameraSpeed(float value) { this->cameraSpeed = value; }
        void sendMatricesToShader();
		void setCameraKeyBindings();
        void pollKeyboardEvents();
        void toggleFreelook();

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

extern Camera CameraManager;

#endif