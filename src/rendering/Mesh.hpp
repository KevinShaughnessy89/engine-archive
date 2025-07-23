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

    MeshVertex() 
    : position(0.0f), normal(0.0f), texCoords(0.0f), tangent(0.0f), bitangent(0.0f) {}
      MeshVertex(const glm::vec4& pos, const glm::vec3& norm, const glm::vec2& tex, 
            const glm::vec3& tan, const glm::vec3& bitan)
    : position(pos), normal(norm), texCoords(tex), tangent(tan), bitangent(bitan) {}

    const glm::vec4& getPosition() const { return position; }
    const glm::vec3& getNormal() const { return normal; }
    const glm::vec2& getTexCoords() const { return texCoords; }
    const glm::vec3& getTangent() const { return tangent; }
    const glm::vec3& getBitangent() const { return bitangent; }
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
    Mesh(std::vector<MeshVertex> vertices);
    Mesh(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices, std::vector<Texture*>&& textures);
    Mesh(std::vector<MeshVertex>&& vertices, std::vector<unsigned int>&& indices, Texture* texture);
    Mesh(Mesh& other) = delete;
    Mesh& operator=(const Mesh&) = delete;
    Mesh(Mesh&& other) noexcept
    : VAO(other.VAO), VBO(other.VBO), EBO(other.EBO),
      vertices(std::move(other.vertices)),
      indices(std::move(other.indices)), 
      textures(std::move(other.textures)),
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
    void setupMesh();
    void setQuad();
    void render(ShaderProgram* shader, int firstFreeTextureId = 0);
    void setUseTriangleStrips(bool value) { this->useTriangleStrips = value; }
    std::vector<glm::vec4> getPositions();
    std::vector<glm::vec3> getNormals();
    std::vector<glm::vec2> getTexCoords();
    std::vector<glm::vec3> getTangents();
    std::vector<glm::vec3> getBitangents();

    GLuint VAO, VBO, EBO;
    std::vector<MeshVertex> vertices;
    std::vector<unsigned int> indices;
    std::vector<VertexAttribute> attributes;
    std::vector<Texture*> textures;
    bool meshSetup = false;
    bool useTriangleStrips = false;

    void cleanUp();
};