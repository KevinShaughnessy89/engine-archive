#ifndef _CAMERA
#define _CAMERA

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/Observer.h"

enum CameraMode {
    FREE,
    FIXED
};

class Camera : public Observer {
std::unordered_map<int, std::function<void()>> cameraKeyBindings;
    public:
        Camera();
        ~Camera();
        
        void insertCallbackFunction(int key, void(Camera::*function)());
        void setcameraKeyBindings();
        
        glm::vec3 cameraPOS;
		glm::vec3 deltaCameraPOS;
        glm::vec3 cameraForward;
        glm::vec3 cameraRight;
        glm::vec3 cameraUp;
        glm::vec3 cameraTarget;
        glm::mat4 projectionMatrix;
        glm::mat4 viewMatrix;
        glm::quat orientation;
        float yaw;
        float pitch;
        float maxYawRate;
		float maxPitchRate;

        int cameraMode = FIXED;
        float cameraSpeed = 0.05f;
		float mouseSensitivity = 1.0f;
        
        AABB cameraAABB;
        void initCameraAABB();
        void updateCameraAABB();
        AABB getCameraAABB() { return cameraAABB; }

		void moveBackward();
        void moveForward();
        void moveLeft();
        void moveRight();
        glm::vec3 lastValidMovementDirection;
        
        void setDirection(float x, float y, float z);
        glm::vec3 getCameraForward() { return cameraForward; }
        glm::vec3 getPosition() { return cameraPOS; }
        glm::vec3 getcameraTarget() { return cameraTarget; }
        void setCameraFront(float x, float y, float z);
		float getMouseSenawsitivity() { return mouseSensitivity; }
        float getYaw() { return yaw; }
        float getPitch() { return pitch; }
        void setMaxYawRate(float value) { this->maxYawRate = glm::radians(value);}
        void setMaxPitchRate(float value) { this->maxPitchRate = glm::radians(value);}
        void setCameraPOS(float x, float y, float z) { this->cameraPOS = glm::vec3(x,y,z); }
        void setYaw(float radians);
        void setPitch(float radians);
        void setCameraSpeed(float value) { this->cameraSpeed = value; }
        void sendMatricesToShader();
		void setCameraKeyBindings();
        void keyboardEvent(int key, int scancode, int action, int mods) override;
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

#endif