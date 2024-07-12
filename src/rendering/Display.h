#ifndef _DISPLAY
#define _DISPLAY

#include "IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/Config.h"
#include "/home/kevinshaughnessy89/engine/src/environment/EnvironmentManager.h"
class Camera;
class ShaderProgram;
class Model;
class LightManager;
class PhysicsManager;
class ProjectileManager;

class Display {

    public:
        Display(LightManager& extLightManager, PhysicsManager& extPhysicsManager, 
        ProjectileManager& extProjectileManager, EnvironmentManager& extEnvironmentManager,
        Camera& extCameraManager);
        ~Display() {
            delete shader;
        }
        ShaderProgram* getShader();
        void loadShader(std::string vertexPath, std::string fragmentPath);
        void useShader();
        void render();
        void renderCrosshair();
        void setOrthographicProjection();
        void setPerspectiveProjection();
        void setDummyInverseTranspose();
        glm::mat4 getShaderViewMatrix();
        ShaderProgram* shader;
        glm::mat4 orthographicMatrix;
        glm::mat4 perspectiveMatrix;


    private:
        PhysicsManager& m_PhysicsManager;
        LightManager& m_LightManager;
        ProjectileManager& m_ProjectileManager;
        EnvironmentManager& m_EnvironmentManager;
        Camera& m_CameraManager;
};

#endif