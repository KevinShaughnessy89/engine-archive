#include "ParticleSystem.hpp"

#include <glm/gtc/random.hpp>

#include "core/Config.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/InstancedModel.hpp"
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
    createModel();
}

std::vector<UniformData>& ParticleSystem::updateModelUniforms() {
    return latestUniforms;
}

void ParticleSystem::createModel() {
    // Quad vertices
    std::vector<MeshVertex> quadMeshVertices = {
        // First vertex
        {
            glm::vec4(-0.5f, 0.5f, 0.0f, 1.0f),  // position
            glm::vec3(0.0f),                     // normal
            glm::vec2(0.0f, 1.0f),               // texCoords
            glm::vec3(0.0f),                     // tangent
            glm::vec3(0.0f)                      // bitangent
        },
        // Second vertex
        {glm::vec4(0.5f, -0.5f, 0.0f, 1.0f), glm::vec3(0.0f), glm::vec2(1.0f, 0.0f),
         glm::vec3(0.0f), glm::vec3(0.0f)},
        // Third vertex
        {glm::vec4(0.5f, 0.5f, 0.0f, 1.0f), glm::vec3(0.0f), glm::vec2(0.5f, 0.5f), glm::vec3(0.0f),
         glm::vec3(0.0f)},
        // Fourth vertex
        {glm::vec4(1.0f, 1.0f, 0.0f, 1.0f), glm::vec3(0.0f), glm::vec2(1.0f, 1.0f), glm::vec3(0.0f),
         glm::vec3(0.0f)},
        // Fifth vertex
        {glm::vec4(0.5f, -0.5f, 0.0f, 1.0f), glm::vec3(0.0f), glm::vec2(0.0f, 0.0f),
         glm::vec3(0.0f), glm::vec3(0.0f)},
        // Sixth vertex
        {glm::vec4(-0.5f, -0.5f, 0.0f, 1.0f), glm::vec3(0.0f), glm::vec2(-0.5f, -0.5f),
         glm::vec3(0.0f), glm::vec3(0.0f)}};

    std::vector<unsigned int> quadIndices = {0, 1, 2, 2, 3, 0};

    model = new InstancedModel(std::move(quadMeshVertices), std::move(quadIndices));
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

InstancedMeshVertex ParticleSystem::particleToInstancedVertex(const Particle& p) {
    InstancedMeshVertex vertex;
    vertex.position = p.position;
    vertex.size = glm::vec3(p.size);  // replicate the float size into a vec3
    vertex.color = glm::vec3(p.color.r, p.color.g, p.color.b);
    return vertex;
}

void ParticleSystem::particlesToVertices() {
    bufferData.clear();
    bufferData.reserve(particles.size());
    for (const auto& p : particles) {
        bufferData.push_back(particleToInstancedVertex(p));
    }
}

void ParticleSystem::render(ShaderProgram* shader, int firstFreeTextureID) {
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    particlesToVertices();

    model->render(shader, firstFreeTextureID, bufferData);

    // Clean up
    glDisable(GL_BLEND);
    glDisable(GL_PROGRAM_POINT_SIZE);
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