#pragma once

#include "core/PrecompiledHeader.hpp"

class Texture;
class ShaderProgram;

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
    Mesh(std::vector<float>&& positions, std::vector<unsigned int>&& indices, std::vector<float> texCoords, std::vector<float>&& normals, std::vector<float>&& tangents,
         std::vector<float>&& bitangents);
    Mesh(std::vector<float>&& positions, std::vector<unsigned int>&& indices, std::vector<float> texCoords, std::vector<float>&& normals, std::vector<float>&& tangents,
         std::vector<float>&& bitangents, std::vector<Texture*> textures);
    Mesh(std::vector<float>&& positions, std::vector<unsigned int>&& indices, std::vector<float> texCoords, std::vector<float>&& normals, std::vector<float>&& tangents,
         std::vector<float>&& bitangents, Texture* texture);
    Mesh(Mesh& other) = delete;
    Mesh& operator=(const Mesh&) = delete;

Mesh(Mesh&& other) noexcept
: VAO(other.VAO), VBO(other.VBO), EBO(other.EBO),
  positions(std::move(other.positions)),
  indices(std::move(other.indices)),
  normals(std::move(other.normals)),
  tangents(std::move(other.tangents)),
  bitangents(std::move(other.bitangents)),
  texCoords(std::move(other.texCoords)),  // assuming you have this member
  textures(other.textures),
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

            positions = std::move(other.positions);
            normals = std::move(other.normals);
            tangents = std::move(other.tangents);
            bitangents = std::move(other.bitangents);
            texCoords = std::move(other.texCoords);
            indices = std::move(other.indices);
            textures = other.textures;
            meshSetup = other.meshSetup;
            
            // Reset other so it won't delete our resources
            other.VAO = 0;
            other.VBO = 0;
            other.EBO = 0;
            other.meshSetup = false;
        }
        return *this;
    }

    void setTexture(std::string name, std::string uniform = "");
    void setupMesh();
    // void setQuad();
    void render(ShaderProgram* shader, int firstFreeTextureId = 0);
    void addTexture(Texture* texture) { textures.push_back(texture); }
    void setUseTriangleStrips(bool value) { this->useTriangleStrips = value; }
    std::vector<float> interleaveVertexData(
        const std::vector<float>& positions,
        const std::vector<float>& normals,
        const std::vector<float>& texCoords,
        const std::vector<float>& tangents,
        const std::vector<float>& bitangents);
    GLuint VAO, VBO, EBO;
    std::vector<float> positions;
    std::vector<float> normals;
    std::vector<float> texCoords;
    std::vector<float> tangents;
    std::vector<float> bitangents;
    std::vector<unsigned int> indices;
    std::vector<Texture*> textures;
    bool meshSetup = false;
    bool useTriangleStrips = false;
    int vertexCount = 0;

    void cleanUp();
};