#ifndef _DISPLAY
#define _DISPLAY

#include "core/PrecompiledHeader.hpp"
#include "rendering/BatchRenderer.hpp"

class ShaderProgram;
class BatchRenderer;
class Model;

class DisplayManager {

    public:
        DisplayManager();
        ~DisplayManager() {
            delete modelShader;
            delete lightShader;
            delete terrainShader;
        }
        BatchRenderer batchRenderer;
        ShaderProgram* getShader(const std::string shaderType);
        ShaderProgram* getModelShader();
        ShaderProgram* getLightShader();
        ShaderProgram* getTerrainShader();
        ShaderProgram* getSkyShader();
        ShaderProgram* getParticleShader();
        BatchRenderer& getBatchRenderer() { return batchRenderer; }
        void setRendererWindowHeight(int height) { batchRenderer.setWindowHeight(height); }
        void setRendererWindowWidth(int width) { batchRenderer.setWindowWidth(width); }
        void loadShaders();
        void useModelShader();
        void useLightShader();
        void useTerrainShader();
        void useSkyShader();
        void useParticleShader();
        void useBlurShader();
        void useCombineShader();
        void useExtractBrightShader();
        ShaderProgram* getBlurShader() { return blurShader; }
        ShaderProgram* getCombineShader() { return combineShader; }
        ShaderProgram* getExtractBrightShader() { return extractBrightShader; }
        ShaderProgram* getSunShader() { return sunShader; }
        void init();
        void render(float currentTime);
        void renderCrosshair();
        void updateViewMatrix();
        void setAspectValues(float frameBufferWidth, float frameBufferHeight);
        void updateProjectionMatrix();
        void setOrthographicProjection();
        void setPerspectiveProjection();
        void setDummyInverseTranspose();
        void updateProjectionMatrices(int screenWidth, int screenHeight);
        glm::mat4 getShaderViewMatrix();
        float farPlane = 10000.0f;
        float nearPlane = 1.0;
        float perspectiveFOV = 60.0f;
        float screenWidth = Config::SCREEN_WIDTH;
        float screenHeight = Config::SCREEN_HEIGHT;
        float aspect;
        ShaderProgram* modelShader;
        ShaderProgram* lightShader;
        ShaderProgram* terrainShader;
        ShaderProgram* skyShader;
        ShaderProgram* particleShader;
        ShaderProgram* blurShader;
        ShaderProgram* combineShader;
        ShaderProgram* sunShader;
        ShaderProgram* extractBrightShader;
        glm::mat4 orthographicMatrix;
        glm::mat4 perspectiveMatrix;
        glm::mat4 getPerspectiveMatrix() { return perspectiveMatrix; }
};

#endif