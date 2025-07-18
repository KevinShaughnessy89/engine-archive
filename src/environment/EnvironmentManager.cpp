#include "EnvironmentManager.hpp"
#include "rendering/ShaderProgram.hpp"
#include "environment/ParticleSystem.hpp"
#include "environment/ChunkManager.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "collision/CollisionManager.hpp"
#include "core/Core.hpp"
#include "rendering/Texture.hpp"
#include "rendering/Mesh.hpp"
#include "rendering/Model.hpp"
#include "rendering/BatchRenderer.hpp"
#include "rendering/TextureManager.hpp"

EnvironmentManager::EnvironmentManager() {
    m_ParticleSystem = new ParticleSystem();
}

EnvironmentManager::~EnvironmentManager() {
    delete m_ParticleSystem;
    m_ParticleSystem = nullptr;
}

void EnvironmentManager::init() {
    
    this->skyShader = Display.getSkyShader();
    this->terrainShader = Display.getTerrainShader();
    this->particleShader = Display.getParticleShader();
    createSkyBoxModel();
    terrainShader->use();
    Chunks.init();
    particleShader->use();
    m_ParticleSystem->initGL();
}

void EnvironmentManager::update(float deltaTime) {
    std::cout << "Updating EnvironmentManager" << std::endl;
    Display.useParticleShader();
    m_ParticleSystem->update(deltaTime);
    // update terrain variables
    Chunks.update();
    // update camera on terrain switch
    if (Chunks.checkGridFlags()) {

    }
}

void EnvironmentManager::draw() {
    renderSkyBox();
    particleShader->use();
    m_ParticleSystem->render(particleShader);
}

void EnvironmentManager::renderSkyBox() {
    glDepthFunc(GL_LEQUAL);

    skyBoxModel->render();
    
    glDepthFunc(GL_LESS);
    // re-set view matrix
    glGetError();
}

void EnvironmentManager::createSkyBoxModel() {

    std::vector<MeshVertex> skyboxVertices = {
        {{-100.0f, 100.0f, -100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{-100.0f, -100.0f, -100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, -100.0f, -100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, 100.0f, -100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{-100.0f, 100.0f, 100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{-100.0f, -100.0f, 100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, -100.0f, 100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, 100.0f, 100.0f, 1.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}}
    };

    std::vector<unsigned int> skyboxIndices = {
        // Front
        0, 1, 2, 2, 3, 0,
        // Right
        3, 2, 6, 6, 7, 3,
        // Back
        7, 6, 5, 5, 4, 7,
        // Left
        4, 5, 1, 1, 0, 4,
        // Top
        4, 0, 3, 3, 7, 4,
        // Bottom
        1, 5, 6, 6, 
    };

    std::vector<std::string> faces = {
        "skybox_right.bmp",
        "skybox_left.bmp",
        "skybox_right.bmp",
        "skybox_down.bmp",
        "skybox_front.bmp",
        "skybox_back.bmp",
    };

    skyBoxModel = new Model(
        skyboxVertices,
        skyboxIndices,
        Textures.getTexture("skyboxTexture"),
        "model"
    );

    std::cout << "Created Model. Creating skybox batch..." << std::endl;

    Display.getBatchRenderer().createBatch("skybox", skyShader);
    Display.getBatchRenderer().addModelUniforms(
        "skybox",
        skyBoxModel,
        std::make_pair(std::string("model"), glm::mat4(1.0f)),
        std::make_pair(std::string("view"), glm::mat4(glm::mat3(Camera.getViewMatrix()))),
        std::make_pair(std::string("projection"), Display.getPerspectiveMatrix())
    );
}