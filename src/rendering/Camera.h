#ifndef _CAMERA
#define _CAMERA

#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/KeyObserver.h"
#include "/home/kevinshaughnessy89/engine/src/MouseObserver.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"


class KeyHandling;
class Terrain;
struct Ray;
struct CollisionResult;
class Triangle;

enum CameraMode {
    FREE,
    FIXED
};

class Camera : public KeyObserver, public MouseObserver {
std::unordered_map<int, std::function<void(float)>> cameraKeyBindings;
    public:
        Camera();
        ~Camera();
        Terrain* terrain;
        Ray cameraRay;
        bool wasGrounded;
        glm::vec3 surfaceNormal;
        Triangle* surfaceTriangle;
        float verticalVelocity;
        float terminalVelocity;
        float gravity;
        bool applyGravity;
        void insertCallbackFunction(int key, void(Camera::*function)(float));
        void setcameraKeyBindings();
        void setTerrain(Terrain* terrain);
        void setTerrainHeight(float distanceToGround);
        void setGroundedStatus(bool collisionDetected);
        void setCurrentTriangle(Triangle* triangle);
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
        glm::vec3 forceAcc;
        Triangle* currentTriangle;
        float cameraInverseMass;
        bool isGrounded;
        float yaw;
        float pitch;
        float maxYawRate;
		float maxPitchRate;
        float terrainHeight;
        float MAX_STEP_SIZE = 0.5;
        const float headHeight = 1.80f;
        int cameraMode = FIXED;
        float cameraSpeed = 0.05f;
		float mouseSensitivity = 1.0f;
        glm::vec3 penetrationCorrection;
        // void initCameraAABB();
        // void updateCameraAABB();
        void onKeyEvent(int key, int scancode, int action, int mods) override;
        void onContinuousInput(float deltaTime, const KeyHandling& keyHandler) override;
        void mouseCursorEvent(double xPosIn, double yposIn);
		void moveBackward(float deltaTime);
        void moveForward(float deltaTime);
        void moveLeft(float deltaTime);
        void moveRight(float deltaTime);
        void addSpringForce(glm::vec3 nextPosition);
        void integrate(float deltaTime);
        glm::vec3 lastValidMovementDirection;
        bool firstMouse;
        float sphereRadius;
        Ray& getCameraRay() {return cameraRay;}
        void setDirection(float x, float y, float z);
        glm::vec3 getCameraPosition() const { return cameraPosition; }
        glm::vec3 getcameraTarget() { return cameraTarget; }
        void setCameraFront(float x, float y, float z);
        float getRadius() { return sphereRadius; }
		float getMouseSenawsitivity() { return mouseSensitivity; }
        float getYaw() { return yaw; }
        float getPitch() { return pitch; }
        void setMaxYawRate(float value) { this->maxYawRate = glm::radians(value);}
        void setMaxPitchRate(float value) { this->maxPitchRate = glm::radians(value);}
        void setCameraPOS(float x, float y, float z) { this->cameraPosition = glm::vec3(x,y,z); }
        void setYaw(float radians);
        void setPitch(float radians);
        void setCameraSpeed(float value) { this->cameraSpeed = value; }
        void sendMatricesToShader();
		void setCameraKeyBindings();
        void toggleFreelook(float deltaTime);

		void Update(float deltaTime);

        void DEBUGVARIABLES_CAMERA();

        glm::mat4 getViewMatrix();
        glm::vec3 getCameraForward();

        glm::vec3 getCameraPOS() {
            return cameraPosition;
        }

        int getViewLoc() {
            GLint prog = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
            return glGetUniformLocation(prog, "view");
        }

        int getViewPosLoc() {
            GLint prog = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
            return glGetUniformLocation(prog, "viewPos");
        }

        int getProjectionLoc() {
            GLint prog = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &prog);
            return glGetUniformLocation(prog, "projection");
        }

    private:

        
};

#endif