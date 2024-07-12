#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/BoundingBox.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Plane.h"

class ShaderProgram;

struct GroundVertex {
    glm::vec3 position;
    glm::vec2 texture;
    glm::vec3 normal;
};

class GroundPlane {
    public:
        std::vector<GroundVertex> vertices;
        std::vector<unsigned int> indices;
        GLuint VAO, VBO, EBO;
        unsigned int textureID;
        glm::mat4 modelMatrix;
        const char* texturePath;
        float size;
        AssetType type;
        Plane boundingVolume;

    public:
        GroundPlane(const char* texturePath, float size, float xOffset, float yOffset, float zOffset);
        void init();
        void loadTexture(const char* texturePath);
        void draw(ShaderProgram* shader);
};

#endif