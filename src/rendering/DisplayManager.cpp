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
  perspectiveMatrix = glm::perspective(glm::radians(45.0f), (float)640 / (float)480, 0.1f, 100.0f);
}

void DisplayManager::loadShaders() {
  renderer = new BatchRenderer();
  modelShader = new ShaderProgram(Config::modelVertexPath, Config::modelFragmentPath);
  lightShader = new ShaderProgram(Config::lightVertexPath, Config::lightFragmentPath);
  terrainShader = new ShaderProgram(Config::terrainVertexPath, Config::terrainFragmentPath);
  skyShader = new ShaderProgram(Config::skyVertexPath, Config::skyFragmentPath);
  particleShader = new ShaderProgram(Config::particleVertexPath, Config::particleFragmentPath);
  createCrosshairMesh();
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

    crosshairModel = new Model(crosshairVertices, "model");
    Display.getBatchRenderer()->createBatch("crosshair", modelShader);
    Display.getBatchRenderer()->addModelUniforms(
        "crosshair",
        crosshairModel,
        std::make_pair(
            std::string("model"), 
            glm::translate(glm::mat4(1.0f), glm::vec3(Config::SCREEN_WIDTH / 2, Config::SCREEN_HEIGHT / 2, 0.0f))
        ),
        std::make_pair(std::string("view"), glm::mat4(1.0f))
    );
}

void DisplayManager::renderCrosshair() {

  glm::mat4 previousViewMatrix = getShaderViewMatrix();

  glDisable(GL_DEPTH_TEST);
  setOrthographicProjection();
  setDummyInverseTranspose();
  glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(Config::SCREEN_WIDTH / 2, Config::SCREEN_HEIGHT / 2, 0.0f));
  
  crosshairModel->render();

  glEnable(GL_DEPTH_TEST);
  setPerspectiveProjection();
  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
}

void DisplayManager::setOrthographicProjection() {
  modelShader->setMat4("projection", this->orthographicMatrix);
}

void DisplayManager::setPerspectiveProjection() {
  modelShader->setMat4("projection", this->perspectiveMatrix);
}

void DisplayManager::render() {  
    
  
    // Before rendering crosshair
    useModelShader();
    renderCrosshair();
}

void DisplayManager::updateViewMatrix() {
    glm::mat4 viewMatrix = Camera.getViewMatrix();
    
    // Update view matrix for model shader
    modelShader->use();
    modelShader->setMat4("view", viewMatrix);
    
    // Update view matrix for light shader
    lightShader->use();
    lightShader->setMat4("view", viewMatrix);
    
    // Update view matrix for terrain shader
    terrainShader->use();
    terrainShader->setMat4("view", viewMatrix);
    
    // Update view matrix for sky shader
    skyShader->use();
    skyShader->setMat4("view", viewMatrix);

    // Update view matrix for particle shader for conversion to billboard matrix
    particleShader->use();
    particleShader->setMat4("view", viewMatrix);
}

void DisplayManager::updateProjectionMatrix() {
    // Update projection matrix for model shader
    modelShader->use();
    modelShader->setMat4("projection", perspectiveMatrix);
    
    // Update projection matrix for light shader
    lightShader->use();
    lightShader->setMat4("projection", perspectiveMatrix);
    
    // Update projection matrix for terrain shader
    terrainShader->use();
    terrainShader->setMat4("projection", perspectiveMatrix);
    
    // Update projection matrix for sky shader
    skyShader->use();
    skyShader->setMat4("projection", perspectiveMatrix);

    particleShader->use();
    particleShader->setMat4("projection", perspectiveMatrix);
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
