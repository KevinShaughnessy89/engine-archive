#pragma once

#include "core/PrecompiledHeader.hpp"

class Texture;
class ShaderProgram;

struct MeshVertex {
    glm::vec4 position;
    glm::vec3 normal;
    glm::vec2 texCoords;
    glm::vec3 tangent;
    glm::vec3 bitangent;

    MeshVertex() {}
    MeshVertex(const glm::vec4& pos, const glm::vec3& norm, const glm::vec2& tex, 
            const glm::vec3& tan, const glm::vec3& bitan)
    : position(pos), normal(norm), texCoords(tex), tangent(tan), bitangent(bitan) {}
};

struct VertexAttribute {
    GLuint index;
    GLint size;
    GLenum type;
    GLboolean normalized;
    GLsizei stride;
    const void *pointer;
};

class Mesh {    
public:
    Mesh(std::vector<MeshVertex> vertices, ShaderProgram* shader);
    Mesh(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, std::vector<Texture*> textures, ShaderProgram* shader);
    Mesh(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, Texture* texture, ShaderProgram* shader);
    Mesh();
    ~Mesh();

    void addVertex(glm::vec3 position, glm::vec3 normal, glm::vec2 texCoords, glm::vec3 tangent, glm::vec3 bitangent);
    void addIndices(const std::vector<unsigned int>& indices);
    void addVertexAttribute(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer);
    void setTexture(std::string name, std::string uniform = "");
    void setShader(ShaderProgram* shader);
    void setupMesh();
    void setQuad(ShaderProgram* shader);
    void render();

    GLuint VAO, VBO, EBO;
    ShaderProgram* shader;
    std::vector<MeshVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<VertexAttribute> attributes;
    std::vector<Texture*> textures;
    bool meshSetup;

    void cleanUp();
};