#include "EnvironmentManager.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/environment/ParticleSystem.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/Camera.h"

EnvironmentManager::EnvironmentManager(Camera& extCameraManager) : 
    terrain(128.0f, 128.0f, 2.5f), 
    m_CameraManager(extCameraManager) {

    m_ParticleSystem = new ParticleSystem();
}

EnvironmentManager::~EnvironmentManager() {
    delete m_ParticleSystem;
    m_ParticleSystem = nullptr;
}

void EnvironmentManager::draw() {

    terrainShader->use();
    terrain.render(terrainShader);
    skyShader->use();
    renderSkyBox();
    particleShader->use();
    particleShader->setVec3("cameraPosition", m_CameraManager.getCameraPosition());
    m_ParticleSystem->render(particleShader);
}

void EnvironmentManager::init(ShaderProgram* skyShader, ShaderProgram* terrainShader, ShaderProgram* particleShader) {
    
    this->skyShader = skyShader;
    this->terrainShader = terrainShader;
    this->particleShader = particleShader;

    skyShader->use();
    initSkyBox();
    terrainShader->use();
    terrain.init("/home/kevinshaughnessy89/engine/assets/terrain/grass.jpg");
    particleShader->use();
    m_ParticleSystem->initGL();
}

void EnvironmentManager::update(float deltaTime) {
    particleShader->use();
    m_ParticleSystem->update(deltaTime, m_CameraManager.cameraPosition, m_CameraManager.cameraForward, m_CameraManager.cameraUp);
}

Terrain* EnvironmentManager::getTerrain() {
    return &terrain;
}

void EnvironmentManager::initSkyBox() {
    
    skyShader->use();
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), skyboxVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(skyboxIndices), skyboxIndices, GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    loadSkyBoxTexture();
}

void EnvironmentManager::loadSkyBoxTexture() {
    
    std::vector<std::string> faces {
        "/home/kevinshaughnessy89/engine/assets/skybox/Gray/vz_gray_right.png",
        "/home/kevinshaughnessy89/engine/assets/skybox/Gray/vz_gray_left.png",
        "/home/kevinshaughnessy89/engine/assets/skybox/Gray/vz_gray_up.png",
        "/home/kevinshaughnessy89/engine/assets/skybox/Gray/vz_gray_down.png",
        "/home/kevinshaughnessy89/engine/assets/skybox/Gray/vz_gray_front.png",
        "/home/kevinshaughnessy89/engine/assets/skybox/Gray/vz_gray_back.png",
    };
    
     GLenum faceText[6] = {
            0x8515,  // GL_TEXTURE_CUBE_MAP_POSITIVE_X
            0x8516,  // GL_TEXTURE_CUBE_MAP_NEGATIVE_X
            0x8517,  // GL_TEXTURE_CUBE_MAP_POSITIVE_Y
            0x8518,  // GL_TEXTURE_CUBE_MAP_NEGATIVE_Y
            0x8519,  // GL_TEXTURE_CUBE_MAP_POSITIVE_Z
            0x851A   // GL_TEXTURE_CUBE_MAP_NEGATIVE_Z
        };
    glGenTextures(1, &skyBoxTexture);

    glBindTexture(GL_TEXTURE_CUBE_MAP, skyBoxTexture);

    int width, height, nrChannels;
    for (unsigned int i = 0; i < faces.size(); i++)
    {
        unsigned char *data = stbi_load(faces[i].c_str(), &width, &height, &nrChannels, 0);

        if (data)
        {
            GLenum internalFormat = (nrChannels == 3) ? GL_RGB8 : GL_RGBA8;
            GLenum format = (nrChannels == 3) ? GL_RGB : GL_RGBA;

            glTexImage2D(faceText[i], 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, data); 
           

            stbi_image_free(data);
        }
        else {
            std::cout << "Cubemap tex failed to load at path: " << faces[i] << std::endl;
            stbi_image_free(data);
        }
    }
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    glBindTexture(GL_TEXTURE_CUBE_MAP, 0);

}

void EnvironmentManager::renderSkyBox() {
    skyShader->use();
    glm::mat4 cameraViewMatrix = m_CameraManager.getViewMatrix();
    glDepthFunc(GL_LEQUAL);
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, skyBoxTexture);
    skyShader->setInt("skyBoxTexture", 0);
    skyShader->setMat4("model", glm::mat4(1.0f));
    skyShader->setMat4("view", glm::mat4(glm::mat3(cameraViewMatrix)));
    GLint activeUnit;
    glGetIntegerv(GL_ACTIVE_TEXTURE, &activeUnit);
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, sizeof(skyboxIndices) / sizeof(skyboxIndices[0]), GL_UNSIGNED_INT, 0);

    glBindVertexArray(0);
    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glDepthFunc(GL_LESS);
    // re-set view matrix
    skyShader->setMat4("view", cameraViewMatrix);
    glGetError();
}

float EnvironmentManager::skyboxVertices[] = {
        // positions          
        -100.0f,  100.0f, -100.0f,
        -100.0f, -100.0f, -100.0f,
        100.0f, -100.0f, -100.0f,
        100.0f,  100.0f, -100.0f,
        -100.0f,  100.0f,  100.0f,
        -100.0f, -100.0f,  100.0f,
        100.0f, -100.0f,  100.0f,
        100.0f,  100.0f,  100.0f,
};

unsigned int EnvironmentManager::skyboxIndices[] = {
        // Front
        0, 1, 2,   2, 3, 0,
        // Right
        3, 2, 6,   6, 7, 3,
        // Back
        7, 6, 5,   5, 4, 7,
        // Left
        4, 5, 1,   1, 0, 4,
        // Top
        4, 0, 3,   3, 7, 4,
        // Bottom
        1, 5, 6,   6, 2, 1
};
