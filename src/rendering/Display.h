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
            delete modelShader;
            delete lightShader;
            delete terrainShader;
        }
        ShaderProgram* getModelShader();
        ShaderProgram* getLightShader();
        ShaderProgram* getTerrainShader();
        ShaderProgram* getSkyShader();
        ShaderProgram* getParticleShader();
        void loadShaders();
        void useModelShader();
        void useLightShader();
        void useTerrainShader();
        void useSkyShader();
        void useParticleShader();
        void render();
        void renderCrosshair();
        void updateViewMatrix();
        void updateProjectionMatrix();
        void setOrthographicProjection();
        void setPerspectiveProjection();
        void setDummyInverseTranspose();
        glm::mat4 getShaderViewMatrix();
        ShaderProgram* modelShader;
        ShaderProgram* lightShader;
        ShaderProgram* terrainShader;
        ShaderProgram* skyShader;
        ShaderProgram* particleShader;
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