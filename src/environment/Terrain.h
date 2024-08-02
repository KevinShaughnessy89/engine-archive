#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"

class ShaderProgram;

struct TVertex {
    glm::vec3 position;
    glm::vec2 texture;
    glm::vec3 normal;
};

class Terrain {
    public:
        std::vector<TVertex> vertices;
        std::vector<size_t> indices;
        std::vector<std::vector<float>> heightMap;
        GLuint VAO, VBO, EBO;
        unsigned int textureID;
        const char* texturePath;
        float height;
        float width;
        float scale;
        float minHeight;
        float maxHeight;

    public:
        Terrain(float width, float height, float scale);
            ~Terrain() = default;
        void generateHeightMap();
        void generateMesh();
        void init(const char* texturePath);
        float getHeight(float x, float z);
        float getCameraHeight(float cameraX, float cameraZ);
        float getMapHeight();
        float getMapWidth();
        float getScale();
        void calculateNormals();
        void loadTexture(const char* texturePath);
        void render(ShaderProgram* shader);
};

#endif