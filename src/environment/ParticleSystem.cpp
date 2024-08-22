#include "ParticleSystem.h"
#include <glm/gtc/random.hpp>

ParticleSystem::ParticleSystem() {

    maxParticles = 100;
    minLifetime = 0.5f;
    maxLifetime = 2.0f;
    startColor = glm::vec4(1.0f);
    endColor = glm::vec4(1.0f);
    gravity = glm::vec3(0.0f, Config::GRAVITY, 0.0f);
}

void ParticleSystem::initGL() {
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);

    glBindVertexArray(VAO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);

    glBufferData(GL_ARRAY_BUFFER, particles.size() * sizeof(Particle), NULL, GL_DYNAMIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 4, GL_FLOAT, GL_FALSE, sizeof(glm::vec4), (void*)offsetof(Particle, color));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 1, GL_FLOAT, GL_FALSE, sizeof(float), (void*)offsetof(Particle, size));

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);
}

void ParticleSystem::draw(const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp) {
    emit(cameraPosition, cameraFront, cameraUp, 20);
    render();
}

Particle ParticleSystem::createParticle(const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp) {
    Particle p;

    // Generate a random position relative to the camera
    float radius = 50.0f; // Adjust this value to change the spawn area size
    float height = 20.0f; // Height above the camera

    // Generate random angles
    float theta = glm::radians(glm::linearRand(0.0f, 360.0f));
    float phi = glm::radians(glm::linearRand(0.0f, 360.0f));

    // Calculate offset from camera
    glm::vec3 offset(
        radius * sin(phi) * cos(theta),
        height,
        radius * sin(phi) * sin(theta)
    );

    // Transform offset to world space
    glm::vec3 right = glm::normalize(glm::cross(cameraFront, cameraUp));
    glm::mat3 cameraSpace(right, cameraUp, -cameraFront);
    offset = cameraSpace * offset;

    // Set particle position
    p.position = cameraPosition + offset;

    // Set initial velocity (e.g., falling downwards for rain)
    p.velocity = glm::vec3(0.0f, -9.8f, 0.0f); // Gravity-like fall

    // Randomize other properties
    p.color = glm::vec4(1.0f); // White color
    p.lifetime = glm::linearRand(minLifetime, maxLifetime);
    p.size = glm::linearRand(minSize, maxSize);

    return p;
}

void ParticleSystem::emit(const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp, unsigned int count) {
    for (unsigned int i = 0; i < count && particles.size() < maxParticles; ++i) {
        particles.push_back(createParticle(cameraPosition, cameraFront, cameraUp));
    }
}

void ParticleSystem::update(float deltaTime) {

    for (auto it = particles.begin(); it != particles.end();) {

        Particle& p = *it;

        p.velocity += gravity * deltaTime;
        p.position += p.velocity * deltaTime;

        p.lifetime -= deltaTime;

        if (p.lifetime > 0) {
            float colorRatio = p.lifetime / maxLifetime;
            p.color = glm::mix(endColor, startColor, colorRatio);

        } else {
            it = particles.erase(it);
        }
    }

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferSubData(GL_ARRAY_BUFFER, 0, particles.size() * sizeof(Particle), particles.data());
}

void ParticleSystem::render() {

    // Bind VAO
    glBindVertexArray(VAO);

    // Update VBO with current particle data
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, particles.size() * sizeof(Particle), particles.data(), GL_DYNAMIC_DRAW);

    // Enable blending for transparency
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    // Draw particles
    glDrawArrays(GL_POINTS, 0, particles.size());

    // Clean up
    glDisable(GL_BLEND);
    glBindVertexArray(0);
    glUseProgram(0);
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
