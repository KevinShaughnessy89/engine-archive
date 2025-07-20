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
}

void EnvironmentManager::renderSkyBox() {
    glDepthFunc(GL_LEQUAL);
    
    glDepthFunc(GL_LESS);
    // re-set view matrix
    glGetError();
}

void EnvironmentManager::createSkyBoxModel() {

    std::vector<MeshVertex> skyboxVertices = {
        {{-100.0f, 100.0f, -100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{-100.0f, -100.0f, -100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, -100.0f, -100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, 100.0f, -100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{-100.0f, 100.0f, 100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{-100.0f, -100.0f, 100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, -100.0f, 100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}},
        {{100.0f, 100.0f, 100.0f, 100.0f}, {0, 0, 0}, {0, 0}, {0, 0, 0}, {0, 0, 0}}
    };

    std::vector<unsigned int> skyboxIndices = {
        // Front
        2, 1, 0, 0, 3, 2,
        // Right
        6, 2, 3, 3, 7, 6,
        // Back
        5, 6, 7, 7, 4, 5,
        // Left
        1, 5, 4, 4, 0, 1,
        // Top
        3, 0, 4, 4, 7, 3,
        // Bottom
        6, 5, 1, 1, 2, 6
    };

    skyBoxModel = new Model(
        skyboxVertices,
        skyboxIndices,
        Textures.getTexture("skyboxTexture")
    );

    Display.getBatchRenderer().createBatch("skybox", Display.getSkyShader());
    Display.getBatchRenderer().addGlobalUniforms(
        "skybox",
        std::make_pair(std::string("projection"), Display.getPerspectiveMatrix()),
        std::make_pair(std::string("view"), Camera.getViewMatrix())
    );
    Display.getBatchRenderer().addModelUniforms(
        "skybox",
        skyBoxModel,
        std::make_pair(std::string("model"), glm::mat4(1.0f)));
}