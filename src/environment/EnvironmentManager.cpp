#define ENABLE_LOGGING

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
#include "core/ModuleManager.hpp"
#include "common/log.hpp"

EnvironmentManager::EnvironmentManager() {
    m_ParticleSystem = new ParticleSystem();
}

EnvironmentManager::~EnvironmentManager() {
    delete m_ParticleSystem;
    m_ParticleSystem = nullptr;
}

void EnvironmentManager::init() {

    createSkyBoxModel();

   // m_ParticleSystem->initGL();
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
    // re-set view matri
    
    glGetError();
}

void EnvironmentManager::createSkyBoxModel() {

    std::vector<float> skyboxPositions = {
        // Vertex 0: {-100.0f, 100.0f, -100.0f, 100.0f}
        -100.0f, 100.0f, -100.0f, 100.0f,
        // Vertex 1: {-100.0f, -100.0f, -100.0f, 100.0f}
        -100.0f, -100.0f, -100.0f, 100.0f,
        // Vertex 2: {100.0f, -100.0f, -100.0f, 100.0f}
        100.0f, -100.0f, -100.0f, 100.0f,
        // Vertex 3: {100.0f, 100.0f, -100.0f, 100.0f}
        100.0f, 100.0f, -100.0f, 100.0f,
        // Vertex 4: {-100.0f, 100.0f, 100.0f, 100.0f}
        -100.0f, 100.0f, 100.0f, 100.0f,
        // Vertex 5: {-100.0f, -100.0f, 100.0f, 100.0f}
        -100.0f, -100.0f, 100.0f, 100.0f,
        // Vertex 6: {100.0f, -100.0f, 100.0f, 100.0f}
        100.0f, -100.0f, 100.0f, 100.0f,
        // Vertex 7: {100.0f, 100.0f, 100.0f, 100.0f}
        100.0f, 100.0f, 100.0f, 100.0f
    };


    std::vector<float> skyboxNormals = {
        // 8 vertices * 3 components each = 24 floats (all zeros)
        0, 0, 0,  // Vertex 0
        0, 0, 0,  // Vertex 1
        0, 0, 0,  // Vertex 2
        0, 0, 0,  // Vertex 3
        0, 0, 0,  // Vertex 4
        0, 0, 0,  // Vertex 5
        0, 0, 0,  // Vertex 6
        0, 0, 0   // Vertex 7
    };

    std::vector<float> skyboxTexCoords = {
        // 8 vertices * 2 components each = 16 floats (all zeros)
        0, 0,  // Vertex 0
        0, 0,  // Vertex 1
        0, 0,  // Vertex 2
        0, 0,  // Vertex 3
        0, 0,  // Vertex 4
        0, 0,  // Vertex 5
        0, 0,  // Vertex 6
        0, 0   // Vertex 7
    };

    std::vector<float> skyboxTangents = {
        // 8 vertices * 3 components each = 24 floats (all zeros)
        0, 0, 0,  // Vertex 0
        0, 0, 0,  // Vertex 1
        0, 0, 0,  // Vertex 2
        0, 0, 0,  // Vertex 3
        0, 0, 0,  // Vertex 4
        0, 0, 0,  // Vertex 5
        0, 0, 0,  // Vertex 6
        0, 0, 0   // Vertex 7
    };

    std::vector<float> skyboxBitangents = {
        // 8 vertices * 3 components each = 24 floats (all zeros)
        0, 0, 0,  // Vertex 0
        0, 0, 0,  // Vertex 1
        0, 0, 0,  // Vertex 2
        0, 0, 0,  // Vertex 3
        0, 0, 0,  // Vertex 4
        0, 0, 0,  // Vertex 5
        0, 0, 0,  // Vertex 6
        0, 0, 0   // Vertex 7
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
    Texture* skyboxTexture = Textures.getTexture("skyboxTexture");

    skyBoxModel = new Model(
        std::move(skyboxPositions),
        std::move(skyboxIndices),
        std::move(skyboxTexCoords),
        std::move(skyboxNormals),
        std::move(skyboxTangents),
        std::move(skyboxBitangents),
        std::move(skyboxTexture)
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