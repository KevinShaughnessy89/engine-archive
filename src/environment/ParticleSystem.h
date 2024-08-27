#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class ShaderProgram;

struct Particle {
    glm::vec3 position;
    glm::vec3 velocity;
    glm::vec4 color;
    float lifetime;
    float size;
};

class ParticleSystem {
public:
    ParticleSystem();
    ~ParticleSystem() = default;

    void initGL();
    void loadTexture(const char* texturePath);
    void update(float deltaTime, const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp);
    void render(ShaderProgram* particleShader);

    void emit(const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp, unsigned int count);
    void setParticleLifetime(float minLifetime, float maxLifetime);
    void setParticleSize(float minSize, float maxSize);
    void setParticleColor(const glm::vec4& startColor, const glm::vec4& endColor);

private:
    std::vector<Particle> particles;
    unsigned int maxParticles;

    glm::vec3 gravity;
    float minLifetime, maxLifetime;
    float minSize, maxSize;
    glm::vec4 startColor, endColor;
    float terminalVelocity;

    GLuint instancedVBO;
    GLuint quadVAO, quadVBO, quadEBO;
    GLuint textureID;

    Particle createParticle(const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp);
};