#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"
#include <glm/gtc/random.hpp>
#include <random>

class ShaderProgram;

class Terrain {
    public:
        int HEIGHTMAP_RESOLUTION = 1024;
        static const int PERM_SIZE = 256;
        std::array<int, PERM_SIZE * 2> perm;
        static const int NUM_GRADIENTS = 12;
        std::array<std::array<float, 3>, NUM_GRADIENTS> gradients;
        void initPermutationTable();
        glm::vec3 calculateVertexPosition(int x, int z, float width, float height, float stepSize);
        // void initGradients();
        float grad(int hash, float x, float y, float z) const;
        std::vector<glm::vec3> vertices;
        std::vector<Triangle> triangles;
        std::vector<unsigned int> indices;
        std::vector<std::vector<float>> heightMap;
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
        float perlin2D(float x, float z);
        float bicubicInterpolateHelper(float p[4][4], float x, float y) const;
        float bicubicNoise(float x, float z) const;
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