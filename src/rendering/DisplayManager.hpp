#pragma once
#include "core/PrecompiledHeader.hpp"
#include "rendering/BatchRenderer.hpp"
#include "rendering/ShaderType.hpp"

class ShaderProgram;
class BatchRenderer;
class Model;
class ComputeShader;

class DisplayManager {
   public:
    DisplayManager();
    ~DisplayManager();
    BatchRenderer batchRenderer;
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
    ShaderProgram* getSunShader() { return sunShader; }
    ShaderProgram* getShadowDepthShader() { return shadowDepthShader; }
    ShaderProgram* getInstancedModelShader() { return instancedModelShader; }
    ComputeShader* getNormalMapShader() { return normalMapShader; }
    void init();
    void render(double currentTime);
    void setAspectValues(float frameBufferWidth, float frameBufferHeight);
    void setOrthographicProjection();
    void setPerspectiveProjection();
    void setDummyInverseTranspose();
    void updateProjectionMatrices(int screenWidth, int screenHeight);
    glm::mat4 getShaderViewMatrix();
    float nearPlane = 0.1f;  // instead of 0.005
    float farPlane =
        1000.0f;  // instead of 10000 -- comfortably beyond world extent, not 18x beyond it
    float perspectiveFOV = 75.0f;  // wider than 60, addresses your "a little narrow" observation
    float screenWidth = Config::SCREEN_WIDTH;
    float screenHeight = Config::SCREEN_HEIGHT;
    float aspect;
    GLuint getModelShaderID();
    GLuint getLightShaderID();
    GLuint getTerrainShaderID();
    GLuint getSkyShaderID();
    GLuint getParticleShaderID();
    GLuint getSunShaderID();
    GLuint getInstancedModelShaderID();
    ShaderProgram* getShaderProgramFromID(GLuint id);
    GLuint getShaderIdFromShaderType(ShaderType shaderType);
    ShaderProgram* getShaderProgramFromType(ShaderType shaderType);

    ShaderProgram* modelShader;
    ShaderProgram* lightShader;
    ShaderProgram* terrainShader;
    ShaderProgram* skyShader;
    ShaderProgram* particleShader;
    ShaderProgram* blurShader;
    ShaderProgram* combineShader;
    ShaderProgram* sunShader;
    ShaderProgram* shadowDepthShader;
    ShaderProgram* instancedModelShader;
    ComputeShader* normalMapShader;
    glm::mat4 orthographicMatrix;
    glm::mat4 perspectiveMatrix;
    glm::mat4 getPerspectiveMatrix() { return perspectiveMatrix; }
};