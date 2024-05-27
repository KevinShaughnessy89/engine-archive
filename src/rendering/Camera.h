#ifndef _CAMERA
#define _CAMERA

#include "IOpenGL.h"

class Camera {

    public:
        Camera();
        ~Camera();
        glm::vec3 cameraPOS;
        glm::vec3 cameraTarget;
        glm::vec3 cameraDirection;
        glm::vec3 cameraRight;
        glm::vec3 worldUp;
        glm::vec3 cameraFront;
        glm::vec3 cameraUp;
        glm::mat4 viewMatrix;
        glm::mat4 projectionMatrix;
        float cameraSpeed;
        float yaw;
        float pitch;
        float mouseSensitivity;

        void moveUp();
        void moveDown();
        void moveRight();
        void moveLeft();

        void setDirection(float x, float y, float z);
        void setCameraFront(float x, float y, float z);
        void setCameraUp();
        float getYaw() { return yaw; }
        float getPitch() { return pitch; }
        void setYaw(float value);
        void setPitch(float value);
        void sendMatricesToShader();

        void recalculateViewMatrix();
        void updateCameraVectors();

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

        int getModelLoc() {
            GLint prog = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
            return glGetUniformLocation(prog, "model");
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