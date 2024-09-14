#ifndef _DISPLAY
#define _DISPLAY

#include "core/PrecompiledHeader.hpp"
class ShaderProgram;

class DisplayManager {

    public:
        DisplayManager();
        ~DisplayManager() {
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
};

#endif