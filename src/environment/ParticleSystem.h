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
    void update(float deltaTime);
    void render();
    void draw(const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp);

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

    GLuint VAO, VBO;

    Particle createParticle(const glm::vec3& cameraPosition, const glm::vec3& cameraFront, const glm::vec3& cameraUp);
};