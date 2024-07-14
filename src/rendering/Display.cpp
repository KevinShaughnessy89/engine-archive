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

void Display::loadShader(std::string vertexPath, std::string fragmentPath) {
  shader = new ShaderProgram(vertexPath, fragmentPath);
}

ShaderProgram* Display::getShader() {
  return shader;
}

void Display::useShader() {
  shader->use();
}

void Display::setDummyInverseTranspose() {
  shader->setMat3("inverseTranspose", glm::mat3(1.0f));
}

glm::mat4 Display::getShaderViewMatrix() {
    GLint uniformLocation = glGetUniformLocation(shader->ID, "view");
    
    if (uniformLocation == -1)
    {
        std::cerr << "Uniform " << "view" << " not found in shader." << std::endl;
        return glm::mat4(1.0f);
    }

    GLfloat matrixArray[16];
    glGetUniformfv(shader->ID, uniformLocation, matrixArray);
    return glm::make_mat4(matrixArray);
}

void Display::renderCrosshair() {

  glm::mat4 previousViewMatrix = getShaderViewMatrix();

  glDisable(GL_DEPTH_TEST);
  setOrthographicProjection();
  setDummyInverseTranspose();
  glm::mat4 modelMatrix = glm::translate(glm::mat4(1.0f), glm::vec3(Config::SCREEN_WIDTH / 2, Config::SCREEN_HEIGHT / 2, 0.0f));
  shader->setMat4("model", modelMatrix);
  shader->setMat4("view", glm::mat4(1.0));
  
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
  shader->setMat4("view", previousViewMatrix);
}

void Display::setOrthographicProjection() {
  shader->setMat4("projection", this->orthographicMatrix);
}

void Display::setPerspectiveProjection() {
  shader->setMat4("projection", this->perspectiveMatrix);
}

void Display::render() {    
    setPerspectiveProjection();
    shader->setMat4("view", m_CameraManager.getViewMatrix());
    shader->setVec3("viewPos", m_CameraManager.getCameraForward());
    m_LightManager.Draw(shader);
    m_PhysicsManager.drawObjects(shader);
    m_ProjectileManager.drawProjectiles(shader);
   // m_EnvironmentManager.draw(shader);
  
    renderCrosshair();
}