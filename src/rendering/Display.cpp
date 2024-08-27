#include "Display.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"
#include "ShaderProgram.h"
#include "Model.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/LightManager.hpp"
#include "/home/kevinshaughnessy89/engine/src/physics/PhysicsManager.h"
#include "/home/kevinshaughnessy89/engine/src/physics/ProjectileManager.hpp"


Display::Display(LightManager& extLightManager, PhysicsManager& extPhysicsManager, ProjectileManager& extProjectileManager, 
                  EnvironmentManager& extEnvironmentManager, Camera& extCameraManager) :
    m_PhysicsManager(extPhysicsManager), 
    m_LightManager(extLightManager), 
    m_ProjectileManager(extProjectileManager),
    m_EnvironmentManager(extEnvironmentManager),
    m_CameraManager(extCameraManager) {
    orthographicMatrix = glm::ortho(0.0f, (float)Config::SCREEN_WIDTH, 0.0f, (float)Config::SCREEN_HEIGHT, -1.0f, 1.0f);
    perspectiveMatrix = glm::perspective(glm::radians(45.0f), (float)640 / (float)480, 0.1f, 100.0f);
}

void Display::loadShaders() {
  modelShader = new ShaderProgram(Config::modelVertexPath, Config::modelFragmentPath);
  lightShader = new ShaderProgram(Config::lightVertexPath, Config::lightFragmentPath);
  terrainShader = new ShaderProgram(Config::terrainVertexPath, Config::terrainFragmentPath);
  skyShader = new ShaderProgram(Config::skyVertexPath, Config::skyFragmentPath);
  particleShader = new ShaderProgram(Config::particleVertexPath, Config::particleFragmentPath);
}

ShaderProgram* Display::getSkyShader() {
  return skyShader;
}

ShaderProgram* Display::getModelShader() {
  return modelShader;
}

ShaderProgram* Display::getLightShader() {
  return lightShader;
}

ShaderProgram* Display::getTerrainShader() {
  return terrainShader;
}

ShaderProgram* Display::getParticleShader() {
  return particleShader;
}

void Display::useModelShader() {
  modelShader->use();
}

void Display::useLightShader() {
  lightShader->use();
}

void Display::useTerrainShader() {
  terrainShader->use();
}

void Display::useSkyShader() {
  skyShader->use();
}

void Display::useParticleShader() {
  particleShader->use();
}

void Display::setDummyInverseTranspose() {
  modelShader->setMat3("inverseTranspose", glm::mat3(1.0f));
}

glm::mat4 Display::getShaderViewMatrix() {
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

void Display::renderCrosshair() {

  glm::mat4 previousViewMatrix = getShaderViewMatrix();

  glDisable(GL_DEPTH_TEST);
  setOrthographicProjection();
  setDummyInverseTranspose();
  glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(Config::SCREEN_WIDTH / 2, Config::SCREEN_HEIGHT / 2, 0.0f));
  modelShader->setMat4("model", modelMatrix);
  modelShader->setMat4("view", glm::mat4(1.0));
  
  static GLuint VAO = 0, VBO = 0;

  if (VAO == 0) {
    float crosshairVertices[] = {
        // Positions      // Tex Coords     // Normals 
        -10.0f,  0.0f, 0.0f,   0.0f, 0.0f,   0.0f, 1.0f, 0.0f,
        10.0f,  0.0f, 0.0f,   0.0f, 0.0f,   0.0f, 1.0f, 0.0f,
        0.0f, -10.0f, 0.0f,   0.0f, 0.0f,   0.0f, 1.0f, 0.0f,
        0.0f,  10.0f, 0.0f,   0.0f, 0.0f,   0.0f, 1.0f, 0.0f
    };

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(crosshairVertices), crosshairVertices, GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(3 * sizeof(float)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, 8 * sizeof(float), (void*)(5 * sizeof(float)));
    //printCrosshairDebugInfo(modelMatrix, perspectiveMatrix, VAO, VBO, crosshairVertices);
  }

  glBindVertexArray(VAO);
  glBindBuffer(GL_ARRAY_BUFFER, VBO);
  glDrawArrays(GL_LINES, 0, 4);

  glEnable(GL_DEPTH_TEST);
  setPerspectiveProjection();
  glBindVertexArray(0);
  glBindBuffer(GL_ARRAY_BUFFER, 0);
  modelShader->setMat4("view", previousViewMatrix);
}

void Display::setOrthographicProjection() {
  modelShader->setMat4("projection", this->orthographicMatrix);
}

void Display::setPerspectiveProjection() {
  modelShader->setMat4("projection", this->perspectiveMatrix);
}

void Display::render() {    
    setPerspectiveProjection();
    updateViewMatrix();
    // Before rendering lights
    useLightShader();
    // lightShader->setMat4("view", m_CameraManager.getViewMatrix());
    lightShader->setVec3("viewPos", m_CameraManager.getCameraForward());
    m_LightManager.Draw(lightShader);
    
    // Before rendering physics objects
    useModelShader();
    // modelShader->setMat4("view", m_CameraManager.getViewMatrix());
    modelShader->setVec3("viewPos", m_CameraManager.getCameraForward());
    m_PhysicsManager.drawObjects(modelShader);
    
    // Before rendering projectiles
    useModelShader();
    m_ProjectileManager.drawProjectiles(modelShader);
    
    // Before rendering environment
    m_EnvironmentManager.draw();
  
    // Before rendering crosshair
    useModelShader();
    renderCrosshair();
}

void Display::updateViewMatrix() {
    glm::mat4 viewMatrix = m_CameraManager.getViewMatrix();
    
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

void Display::updateProjectionMatrix() {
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