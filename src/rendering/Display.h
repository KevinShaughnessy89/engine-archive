#ifndef _DISPLAY
#define _DISPLAY

#include "IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/Config.h"
class Camera;
class ShaderProgram;
class Model;
class LightManager;
class PhysicsManager;
class ProjectileManager;

class Display {

    public:
        Display(LightManager& extLightManager, PhysicsManager& extPhysicsManager, ProjectileManager& extProjectileManager);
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
        void printCrosshairDebugInfo(const glm::mat4& modelMatrix, const glm::mat4& projectionMatrix, GLuint VAO, GLuint VBO, const float* crosshairVertices);


    private:
        PhysicsManager& m_PhysicsManager;
        LightManager& m_LightManager;
        ProjectileManager& m_ProjectileManager;
};

#endif