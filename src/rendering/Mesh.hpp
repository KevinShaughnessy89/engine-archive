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
    Mesh();
    ~Mesh();
    Mesh(std::vector<MeshVertex> vertices, ShaderProgram* shader);
    Mesh(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices, std::vector<Texture*>&& textures, ShaderProgram* shader);
    Mesh(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices, Texture* texture, ShaderProgram* shader);

    Mesh(Mesh&& other) noexcept
    : VAO(other.VAO), VBO(other.VBO), EBO(other.EBO),
      vertices(std::move(other.vertices)),
      indices(std::move(other.indices)), 
      textures(std::move(other.textures)),
      shader(other.shader),
      meshSetup(other.meshSetup) {
     
        other.VAO = 0;
        other.VBO = 0;
        other.EBO = 0;
    }

    Mesh& operator=(Mesh&& other) noexcept {
        if (&other != this) {
            cleanUp();

            VAO = other.VAO;
            VBO = other.VBO;
            EBO = other.EBO;

            vertices = std::move(other.vertices);
            indices = std::move(other.indices);
                    textures = std::move(other.textures);
            shader = other.shader;
            meshSetup = other.meshSetup;
            
            // Reset other so it won't delete our resources
            other.VAO = 0;
            other.VBO = 0;
            other.EBO = 0;
            other.meshSetup = false;
        }
        return *this;
    }

    void addVertex(glm::vec3 position, glm::vec3 normal, glm::vec2 texCoords, glm::vec3 tangent, glm::vec3 bitangent);
    void addIndices(const std::vector<unsigned int>& indices);
    void addVertexAttribute(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer);
    void setTexture(std::string name, std::string uniform = "");
    void setShader(ShaderProgram* shader);
    void setupMesh();
    void setQuad(ShaderProgram* shader);
    void render();
    void setUseTriangleStrips(bool value) { this->useTriangleStrips = value; }

    GLuint VAO, VBO, EBO;
    ShaderProgram* shader;
    std::vector<MeshVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<VertexAttribute> attributes;
    std::vector<Texture*> textures;
    bool meshSetup;
    bool useTriangleStrips = false;

    void cleanUp();
};