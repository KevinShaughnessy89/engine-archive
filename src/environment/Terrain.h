#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include <glm/gtc/random.hpp>

class ShaderProgram;

struct TVertex {
    glm::vec3 position;
    glm::vec2 texture;
    glm::vec3 normal;
};

class Terrain {
    public:
        int HEIGHTMAP_RESOLUTION = 1024;
        std::vector<TVertex> vertices;
        std::vector<size_t> indices;
        std::vector<std::vector<float>> heightMap;
        std::vector<std::vector<glm::vec2>> gradients;
        GLuint VAO, VBO, EBO;
        unsigned int textureID;
        const char* texturePath;
        float height;
        float width;
        float scale;
        float minHeight;
        float maxHeight;
        int resolution = 4;

    public:
        Terrain(float width, float height, float scale);
            ~Terrain() = default;
        void generateHeightMap();
        void generateMesh();
        float smoothstep(float t);
        void laplacianSmooth(int iterations, float lambda);
        float lerp(float a, float b, float t);
        float perlin2D(float x, float z, const std::vector<std::vector<glm::vec2>>& gradients);
        float octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity);
        float getHeightAtWorld(float worldX, float worldZ);
        float dotProductGradientDistance(int ix, int iz, float x, float z, const std::vector<std::vector<glm::vec2>>& gradients);        std::vector<std::vector<glm::vec2>> generateGradientVector();
        void init(const char* texturePath);
        float heightMapAt(float x, float z);
        float getWorldHeight(float worldX, float worldZ);
        // float findCameraHeight(float worldX, float worldZ);
        float getMapHeight();
        float getMapWidth();
        float getScale();
        void calculateNormals();
        void loadTexture(const char* texturePath);
        void render(ShaderProgram* shader);
};

#endif