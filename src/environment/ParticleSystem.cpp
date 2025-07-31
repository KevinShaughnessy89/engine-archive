#include "ParticleSystem.hpp"

#include <glm/gtc/random.hpp>

#include "core/Config.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/ShaderProgram.hpp"

ParticleSystem::ParticleSystem() {
    maxParticles = 2000;
    minLifetime = 3.0f;
    maxLifetime = 6.0f;
    minSize = 0.1f;
    maxSize = 0.2f;
    startColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);
    endColor = glm::vec4(1.0f, 1.0f, 1.0f, 0.0f);
    gravity = glm::vec3(0.0f, Config::GRAVITY, 0.0f);
    terminalVelocity = -9.81f;
}

void ParticleSystem::initGL() {
    // Quad vertices
    float quadVertices[] = {// positions   // texture coords
                            -0.5f, 0.5f,  0.0f, 1.0f, 0.5f,  0.5f,  1.0f, 1.0f,
                            0.5f,  -0.5f, 1.0f, 0.0f, -0.5f, -0.5f, 0.0f, 0.0f};
    unsigned int quadIndices[] = {0, 1, 2, 2, 3, 0};

    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);
    glGenBuffers(1, &quadEBO);

    glBindVertexArray(quadVAO);

    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, quadEBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof(quadIndices), quadIndices, GL_STATIC_DRAW);

    // position attribute
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    // texture coord attribute
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));

    // Set up instanced attributes
    glGenBuffers(1, &instancedVBO);
    glBindBuffer(GL_ARRAY_BUFFER, instancedVBO);
    glBufferData(GL_ARRAY_BUFFER, maxParticles * sizeof(Particle), NULL, GL_DYNAMIC_DRAW);

    // position (instanced)
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 3, GL_FLOAT, GL_FALSE, sizeof(Particle),
                          (void*)offsetof(Particle, position));
    glVertexAttribDivisor(2, 1);

    // size (instanced)
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 1, GL_FLOAT, GL_FALSE, sizeof(Particle),
                          (void*)offsetof(Particle, size));
    glVertexAttribDivisor(3, 1);

    // color (instanced)
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 4, GL_FLOAT, GL_FALSE, sizeof(Particle),
                          (void*)offsetof(Particle, color));
    glVertexAttribDivisor(4, 1);

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    std::string pathString = Config::ProjectRootDir + "/assets/weather/raindrop.png";
    loadTexture(pathString.c_str());
}

void ParticleSystem::loadTexture(const char* texturePath) {
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Set the texture wrapping parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);

    // Set texture filtering parameters
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

    // Load image
    int width, height, nrChannels;
    unsigned char* data = stbi_load(texturePath, &width, &height, &nrChannels, 0);
    if (data) {
        GLenum format = nrChannels == 4 ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Failed to load texture" << std::endl;
    }
    stbi_image_free(data);
    glBindVertexArray(0);
}

Particle ParticleSystem::createParticle() {
    Particle p;

    // Generate a random position relative to the camera
    float radius = 25.0f;  // Adjust this value to change the spawn area size
    float height = 10.0f;  // Height above the camera

    // Generate random angles
    float theta = glm::radians(glm::linearRand(0.0f, 360.0f));
    float phi = glm::radians(glm::linearRand(0.0f, 360.0f));

    // Calculate offset from camera
    glm::vec3 offset(radius * sin(phi) * cos(theta), height, radius * sin(phi) * sin(theta));

    // Transform offset to world space
    glm::vec3 right = glm::normalize(glm::cross(Camera.getCameraForward(), Camera.getCameraUp()));
    glm::mat3 cameraSpace(right, Camera.getCameraUp(), -Camera.getCameraForward());
    offset = cameraSpace * offset;
    // Set particle position
    p.position = Camera.getCameraPosition() + offset;
    // Set a very small downward velocity
    p.velocity = glm::vec3(glm::linearRand(0.5f, 1.0f), -0.01f, glm::linearRand(0.5f, 1.0f));

    p.lifetime = glm::linearRand(minLifetime, maxLifetime);
    p.size = glm::linearRand(minSize, maxSize);
    p.color = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f);

    return p;
}

void ParticleSystem::emit(unsigned int count) {
    for (unsigned int i = 0; i < count && particles.size() < maxParticles; ++i) {
        particles.push_back(createParticle());
    }
}

void ParticleSystem::update(double deltaTime) {
    for (auto it = particles.begin(); it != particles.end();) {
        Particle& p = *it;

        // Apply very slow downward movement
        p.position.x += p.velocity.x * deltaTime;
        p.position.y += terminalVelocity * deltaTime;
        p.position.z += p.velocity.z * deltaTime;

        p.lifetime -= deltaTime;

        if (p.lifetime <= 0) {
            it = particles.erase(it);
        } else {
            ++it;
        }
    }

    emit(10);
}

void ParticleSystem::render(ShaderProgram* particleShader) {
    // // Bind VAO
    // glBindVertexArray(quadVAO);

    // // Update VBO with current particle data
    // glBindBuffer(GL_ARRAY_BUFFER, instancedVBO);
    // glBufferSubData(GL_ARRAY_BUFFER, 0, particles.size() * sizeof(Particle), particles.data());
    // glBindTexture(GL_TEXTURE_2D, textureID);
    // particleShader->setInt("rainTexture", 0);
    // particleShader->setVec3("cameraPosition", Camera.getCameraPosition());
    // particleShader->setMat4("projection", Display.getPerspectiveMatrix());
    // particleShader->setMat4("view", Camera.getViewMatrix());
    // // Enable blending for transparency
    // glEnable(GL_BLEND);
    // glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // // Draw particles
    // glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0, particles.size());

    // // Clean up
    // glDisable(GL_BLEND);
    // glDisable(GL_PROGRAM_POINT_SIZE);
    // glBindVertexArray(0);
    // glUseProgram(0);
}

void ParticleSystem::setParticleLifetime(float minLifetime, float maxLifetime) {
    this->minLifetime = minLifetime;
    this->maxLifetime = maxLifetime;
}

void ParticleSystem::setParticleSize(float minSize, float maxSize) {
    this->minSize = minSize;
    this->maxSize = maxSize;
}
void ParticleSystem::setParticleColor(const glm::vec4& startColor, const glm::vec4& endColor) {
    this->startColor = startColor;
    this->endColor = endColor;
}