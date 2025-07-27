#include "DisplayManager.hpp"
#include "rendering/CameraManager.hpp"
#include "ShaderProgram.hpp"
#include "Model.hpp"
#include "environment/EnvironmentManager.hpp"
#include "rendering/LightManager.hpp"
#include "physics/PhysicsManager.hpp"
#include "physics/ProjectileManager.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "rendering/BatchRenderer.hpp"
#include "rendering/Model.hpp"
#include "rendering/Texture.hpp"

DisplayManager::DisplayManager() {
  orthographicMatrix = glm::ortho(0.0f, (float)Config::SCREEN_WIDTH, 0.0f, (float)Config::SCREEN_HEIGHT, -1.0f, 1.0f);
  perspectiveMatrix = glm::perspective(glm::radians(perspectiveFOV), aspect, nearPlane, farPlane);
}

void DisplayManager::init() {
  batchRenderer.updateDisplayUniforms(perspectiveMatrix);
  batchRenderer.init();
}

void DisplayManager::updateProjectionMatrices(int screenWidth, int screenHeight) {
    orthographicMatrix = glm::ortho(0.0f, (float)screenWidth, 0.0f, (float)screenHeight, -1.0f, 1.0f);
    perspectiveMatrix = glm::perspective(glm::radians(perspectiveFOV), aspect, nearPlane, farPlane);
}

void DisplayManager::setAspectValues(float frameBufferWidth, float frameBufferHeight) {
    this->screenWidth = frameBufferWidth;
    this->screenHeight = frameBufferHeight;
    this->aspect = frameBufferWidth / frameBufferHeight;
    updateProjectionMatrices(screenWidth, screenHeight);}

void DisplayManager::loadShaders() {
  modelShader = new ShaderProgram(Config::modelVertexPath, Config::modelFragmentPath);
  lightShader = new ShaderProgram(Config::lightVertexPath, Config::lightFragmentPath);
  terrainShader = new ShaderProgram(Config::terrainVertexPath, Config::terrainFragmentPath);
  skyShader = new ShaderProgram(Config::skyVertexPath, Config::skyFragmentPath);
  particleShader = new ShaderProgram(Config::particleVertexPath, Config::particleFragmentPath);
  combineShader = new ShaderProgram(Config::combineVertexPath, Config::combineFragmentPath);
  blurShader = new ShaderProgram(Config::blurVertexPath, Config::blurFragmentPath);
  extractBrightShader = new ShaderProgram(Config::extractBrightVertexPath, Config::extractBrightFragmentPath);
  passThroughShader = new ShaderProgram(Config::passThroughVertexPath, Config::passThroughFragmentPath);

}

ShaderProgram* DisplayManager::getSkyShader() {
  std::cout << "getSkyShader called" << std::endl;
  return skyShader;
}

ShaderProgram* DisplayManager::getModelShader() {
  std::cout << "getModelShader called" << std::endl;
  return modelShader;
}

ShaderProgram* DisplayManager::getLightShader() {
  std::cout << "getLightShader called" << std::endl;
  return lightShader;
}

ShaderProgram* DisplayManager::getTerrainShader() {
  std::cout << "getTerrainShader called" << std::endl;
  return terrainShader;
}

ShaderProgram* DisplayManager::getParticleShader() {
  std::cout << "getParticleShader called" << std::endl;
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

void DisplayManager::useExtractBrightShader() {
  extractBrightShader->use();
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
    
    if (uniformLocation == -1)
    {
        std::cerr << "Uniform " << "view" << " not found in shader." << std::endl;
        return glm::mat4(1.0f);
    }

    GLfloat matrixArray[16];
    glGetUniformfv(modelShader->ID, uniformLocation, matrixArray);
    return glm::make_mat4(matrixArray);
}

void DisplayManager::createCrosshairMesh() {

  std::vector<MeshVertex> crosshairVertices = {
      // Position                           // Normal                 // TexCoords       // Tangent        // Bitangent
      {glm::vec4(-10.0f, 0.0f, 0.0f, 1.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f)},
      {glm::vec4(10.0f, 0.0f, 0.0f, 1.0f),  glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f)},
      {glm::vec4(0.0f, -10.0f, 0.0f, 1.0f), glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f)},
      {glm::vec4(0.0f, 10.0f, 0.0f, 1.0f),  glm::vec3(0.0f, 1.0f, 0.0f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f)}
  };

    crosshairModel = new Model(crosshairVertices);

    Display.getBatchRenderer().createBatch("crosshair", modelShader);

    Display.getBatchRenderer().addGlobalUniforms(
      "crosshair", 
      std::make_pair(std::string("projection"), orthographicMatrix),
      std::make_pair(std::string("view"), glm::mat4(1.0f)),
      std::make_pair(std::string("inverseTranspose"), glm::mat3(1.0f)));

    Display.getBatchRenderer().addModelUniforms(
        "crosshair",
        crosshairModel,
        std::make_pair(
            std::string("model"), glm::translate(glm::mat4(1.0f), glm::vec3(Config::SCREEN_WIDTH / 2, Config::SCREEN_HEIGHT / 2, 0.0f)
        )));
}

void DisplayManager::setOrthographicProjection() {
  modelShader->setMat4("projection", this->orthographicMatrix);
}

void DisplayManager::setPerspectiveProjection() {
  modelShader->setMat4("projection", this->perspectiveMatrix);
}

void DisplayManager::render() {  
    
    Display.getBatchRenderer().renderBatches();

}

constexpr uint64_t hash(std::string_view str) {
    uint64_t hash = 5381;
    for (char c : str) {
        hash = ((hash << 5) + hash) + c;
    }
    return hash;
}

ShaderProgram* DisplayManager::getShader(const std::string shaderType)
{

  ShaderProgram* shader = nullptr;

  switch (hash(shaderType)) {
    case hash("model"):
        shader = getModelShader();
        break;
    case hash("light"):
        shader = getLightShader();
        break;
    case hash("terrain"):
        shader = getTerrainShader();
        break;
    case hash("sky"):
        shader = getSkyShader();
        break;
    case hash("particle"):
        shader = getParticleShader();
        break;
    default:
        std::cout << "Cannot find shader " << shaderType << std::endl;
        break;
  }

    return shader;
}
