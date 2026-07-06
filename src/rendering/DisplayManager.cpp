#include "DisplayManager.hpp"

#include "ComputeShader.hpp"
#include "Model.hpp"
#include "ShaderProgram.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "environment/EnvironmentManager.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "rendering/BatchRenderer.hpp"
#include "rendering/Camera.hpp"
#include "rendering/LightManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/Texture.hpp"

DisplayManager::DisplayManager() {
    orthographicMatrix = glm::ortho(0.0f, (float)Config::SCREEN_WIDTH, 0.0f,
                                    (float)Config::SCREEN_HEIGHT, -1.0f, 1.0f);
    perspectiveMatrix = glm::perspective(glm::radians(perspectiveFOV), aspect, nearPlane, farPlane);
}

DisplayManager::~DisplayManager() {
    delete modelShader;
    delete lightShader;
    delete terrainShader;
}

void DisplayManager::init() {
    batchRenderer.init();
}

void DisplayManager::updateProjectionMatrices(int screenWidth, int screenHeight) {
    orthographicMatrix =
        glm::ortho(0.0f, (float)screenWidth, 0.0f, (float)screenHeight, -1.0f, 1.0f);
    perspectiveMatrix = glm::perspective(glm::radians(perspectiveFOV), aspect, nearPlane, farPlane);
}

void DisplayManager::setAspectValues(float frameBufferWidth, float frameBufferHeight) {
    this->screenWidth = frameBufferWidth;
    this->screenHeight = frameBufferHeight;
    this->aspect = frameBufferWidth / frameBufferHeight;
    updateProjectionMatrices(screenWidth, screenHeight);
}

void DisplayManager::loadShaders() {
    modelShader = new ShaderProgram(Config::modelVertexPath, Config::modelFragmentPath);
    lightShader = new ShaderProgram(Config::lightVertexPath, Config::lightFragmentPath);
    terrainShader = new ShaderProgram(Config::terrainVertexPath, Config::terrainFragmentPath);
    skyShader = new ShaderProgram(Config::skyVertexPath, Config::skyFragmentPath);
    particleShader = new ShaderProgram(Config::particleVertexPath, Config::particleFragmentPath);
    combineShader = new ShaderProgram(Config::combineVertexPath, Config::combineFragmentPath);
    blurShader = new ShaderProgram(Config::blurVertexPath, Config::blurFragmentPath);
    sunShader = new ShaderProgram(Config::sunVertexPath, Config::sunFragmentPath);
    normalMapShader = new ComputeShader(Config::computeShaderPath);
}

ShaderProgram* DisplayManager::getSkyShader() {
    return skyShader;
}

ShaderProgram* DisplayManager::getModelShader() {
    return modelShader;
}

ShaderProgram* DisplayManager::getLightShader() {
    return lightShader;
}

ShaderProgram* DisplayManager::getTerrainShader() {
    return terrainShader;
}

ShaderProgram* DisplayManager::getParticleShader() {
    return particleShader;
}

void DisplayManager::useModelShader() {
    modelShader->use();
}

void DisplayManager::useLightShader() {
    lightShader->use();
}

void DisplayManager::useBlurShader() {
    blurShader->use();
}

void DisplayManager::useCombineShader() {
    combineShader->use();
}

void DisplayManager::useTerrainShader() {
    terrainShader->use();
}

void DisplayManager::useSkyShader() {
    skyShader->use();
}

void DisplayManager::useParticleShader() {
    particleShader->use();
}

void DisplayManager::setDummyInverseTranspose() {
    modelShader->setMat3("inverseTranspose", glm::mat3(1.0f));
}

glm::mat4 DisplayManager::getShaderViewMatrix() {
    GLint uniformLocation = glGetUniformLocation(modelShader->ID, "view");

    if (uniformLocation == -1) {
        std::cerr << "Uniform " << "view" << " not found in shader." << std::endl;
        return glm::mat4(1.0f);
    }

    GLfloat matrixArray[16];
    glGetUniformfv(modelShader->ID, uniformLocation, matrixArray);
    return glm::make_mat4(matrixArray);
}

void DisplayManager::setOrthographicProjection() {
    modelShader->setMat4("projection", this->orthographicMatrix);
}

void DisplayManager::setPerspectiveProjection() {
    modelShader->setMat4("projection", this->perspectiveMatrix);
}

void DisplayManager::render(double currentTime) {
    Display.getBatchRenderer().renderBatches(currentTime);
}

ShaderProgram* DisplayManager::getShaderProgramFromID(GLuint id) {
    if (modelShader && id == modelShader->ID) return modelShader;
    if (lightShader && id == lightShader->ID) return lightShader;
    if (terrainShader && id == terrainShader->ID) return terrainShader;
    if (skyShader && id == skyShader->ID) return skyShader;
    if (particleShader && id == particleShader->ID) return particleShader;
    if (sunShader && id == sunShader->ID) return sunShader;

    return nullptr;
}

GLuint DisplayManager::getModelShaderID() {
    return modelShader->ID;
};
GLuint DisplayManager::getLightShaderID() {
    return lightShader->ID;
};
GLuint DisplayManager::getTerrainShaderID() {
    return terrainShader->ID;
};
GLuint DisplayManager::getSkyShaderID() {
    return skyShader->ID;
};
GLuint DisplayManager::getParticleShaderID() {
    return particleShader->ID;
};
GLuint DisplayManager::getSunShaderID() {
    return sunShader->ID;
};

GLuint DisplayManager::getShaderIdFromShaderType(ShaderType shaderType) {
    switch (shaderType) {
        case ShaderType::Model:
            return modelShader->ID;
        case ShaderType::Light:
            return lightShader->ID;
        case ShaderType::Terrain:
            return terrainShader->ID;
        case ShaderType::Sky:
            return skyShader->ID;
        case ShaderType::Particle:
            return particleShader->ID;
        case ShaderType::Blur:
            return blurShader->ID;
        case ShaderType::Combine:
            return combineShader->ID;
        case ShaderType::Sun:
            return sunShader->ID;
        case ShaderType::NormalMap:
            return normalMapShader->ID;
    }

    return 0;
};