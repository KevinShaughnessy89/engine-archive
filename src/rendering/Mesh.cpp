#include "Mesh.hpp"
#include "rendering/Texture.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/TextureManager.hpp"
#include "core/Core.hpp"
        #include <thread>


Mesh::~Mesh() {
    cleanUp();
}

Mesh::Mesh() :
    VAO(0), 
    VBO(0), 
    EBO(0), 
    meshSetup(false) {}

Mesh::Mesh(
    std::vector<float>&& positions, std::vector<unsigned int>&& indices, std::vector<float> texCoords,
    std::vector<float>&& normals, std::vector<float>&& tangents,
    std::vector<float>&& bitangents)
    : positions(std::move(positions)),
      indices(std::move(indices)),
      texCoords(std::move(texCoords)),
      normals(std::move(normals)),
      tangents(std::move(tangents)),
      bitangents(std::move(bitangents)),
      VAO(0), VBO(0), EBO(0), meshSetup(false) {
    setupMesh();
}

Mesh::Mesh(
    std::vector<float>&& positions, std::vector<unsigned int>&& indices, std::vector<float> texCoords,
    std::vector<float>&& normals, std::vector<float>&& tangents,
    std::vector<float>&& bitangents, std::vector<Texture*> textures)
    : positions(std::move(positions)),
      indices(std::move(indices)),
      texCoords(std::move(texCoords)),
      normals(std::move(normals)),
      tangents(std::move(tangents)),
      bitangents(std::move(bitangents)),
      textures(textures),
      VAO(0), VBO(0), EBO(0), meshSetup(false) {
    if (textures.empty() || std::any_of(textures.begin(), textures.end(), [](Texture* t) { return t == nullptr; })) {
        std::cout << "Warning: texture is null or textures vector is empty." << std::endl;
    }
    setupMesh();
}

Mesh::Mesh(
    std::vector<float>&& positions, std::vector<unsigned int>&& indices, std::vector<float> texCoords,
    std::vector<float>&& normals, std::vector<float>&& tangents,
    std::vector<float>&& bitangents, Texture* texture)
    : positions(std::move(positions)),
      indices(std::move(indices)),
      normals(std::move(normals)),
      texCoords(std::move(texCoords)),
      tangents(std::move(tangents)),
      bitangents(std::move(bitangents)),
      VAO(0), VBO(0), EBO(0), meshSetup(false) {
    this->textures.push_back(texture);
    setupMesh();
}

void Mesh::setTexture(std::string textureName, std::string uniform) {
    Texture* texture = Textures.getTexture(textureName);
    texture->setUniform(uniform);
    textures.push_back(texture);
    meshSetup = false;
}

// void Mesh::setQuad() {

//     addVertex(glm::vec3(-1.0f,  1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(0.0f, 1.0f), glm::vec3(0.0f), glm::vec3(0.0f));
//     addVertex(glm::vec3(1.0f,  1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(1.0f, 1.0f), glm::vec3(0.0f), glm::vec3(0.0f));
//     addVertex(glm::vec3(1.0f, -1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(1.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f));
//     addVertex(glm::vec3( -1.0f, -1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f));

//     static std::vector<unsigned int> quadIndices = {
//         0, 1, 2,   // first triangle
//         2, 3, 0    // second triangle
//     };
//     addIndices(quadIndices);

//     setupMesh();

//     std::cout << "setupMesh running on thread " << std::this_thread::get_id() << std::endl;

//     meshSetup = true;
// }

void Mesh::setupMesh() {
    if (meshSetup) {
        std::cout << "Mesh already set up, skipping setup." << std::endl;
        return;
    }

    cleanUp();
    glGenVertexArrays(1, &VAO);

    if (glGetError() != GL_NO_ERROR) {
        std::cerr << "Error before glBindVertexArray" << std::endl;
    }

    std::vector<float> flattenedVertexArray = interleaveVertexData(positions, normals, texCoords, tangents, bitangents);

    glBindVertexArray(VAO);

    glGenBuffers(1, &VBO);
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, flattenedVertexArray.size() * sizeof(float), flattenedVertexArray.data(), GL_STATIC_DRAW);

    if (!indices.empty()) {
        for (unsigned i = 0; i < indices.size(); ++i) {
            assert(indices[i] < vertexCount && "Index buffer references nonexistent vertex");
        }
        glGenBuffers(1, &EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    }

    // Each vertex is 15 floats: 4 position + 3 normal + 2 texCoords + 3 tangent + 3 bitangent
    const int stride = 15 * sizeof(float);

    // position coords (4 floats starting at offset 0)
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 4, GL_FLOAT, GL_FALSE, stride, (void*)0);

    // vertex normals (3 floats starting at offset 4 * sizeof(float))
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, stride, (void*)(4 * sizeof(float)));

    // vertex texture coords (2 floats starting at offset 7 * sizeof(float))
    glEnableVertexAttribArray(2);
    glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, stride, (void*)(7 * sizeof(float)));

    // tangent coords (3 floats starting at offset 9 * sizeof(float))
    glEnableVertexAttribArray(3);
    glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, stride, (void*)(9 * sizeof(float)));

    // bitangent coords (3 floats starting at offset 12 * sizeof(float))
    glEnableVertexAttribArray(4);
    glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, stride, (void*)(12 * sizeof(float)));

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cerr << "GL Error after VAO creation: " << err << std::endl;
    }

    std::cout << "AFTER SETTING UP: VBO - " << VBO << std::endl;

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    meshSetup = true;
}

void Mesh::render(ShaderProgram* shader, int firstFreeTextureId) {

    if (meshSetup) {
        // bind appropriate textures
        for (unsigned int i = firstFreeTextureId; i < textures.size(); i++) {
            textures[i]->bindTexture(shader, i);
        }

        glBindVertexArray(VAO);
        
        if (indices.size() > 0) {
            if (!this->useTriangleStrips) {
                glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()), GL_UNSIGNED_INT, 0);
            } else {
                glDrawElements(GL_TRIANGLE_STRIP, static_cast<unsigned int>(indices.size()), GL_UNSIGNED_INT, 0);
            }
        } else {
            glDrawArrays(GL_TRIANGLES, 0, vertexCount);
        }

        GLenum err = glGetError();
        if (err != GL_NO_ERROR) {
            std::cerr << "GL Error after draw call: " << err << std::endl;

            GLint currentProgram = 0;
            glGetIntegerv(GL_CURRENT_PROGRAM, &currentProgram);
            std::cout << "Active shader program: " << currentProgram << std::endl;

            GLint currentVAO = 0;
            glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &currentVAO);
            std::cout << "Bound VAO: " << currentVAO << std::endl;

            GLint currentVBO = 0;
            glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &currentVBO);
            std::cout << "Bound VBO: " << currentVBO << std::endl;

            GLint currentEBO = 0;
            glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &currentEBO);
            std::cout << "Bound EBO: " << currentEBO << std::endl;

            GLint boundTex = 0;
            glGetIntegerv(GL_TEXTURE_BINDING_2D, &boundTex);
            std::cout << "Texture bound: " << boundTex << std::endl;

            for (int i = 0; i < 5; ++i) {
                GLboolean enabled;
                glGetVertexAttribiv(i, GL_VERTEX_ATTRIB_ARRAY_ENABLED, (GLint*)&enabled);
                std::cout << "Attribute " << i << " enabled: " << (enabled ? "Yes" : "No") << std::endl;
            }
        }

        glBindVertexArray(0);
        glActiveTexture(GL_TEXTURE0);
    }
}

std::vector<float> Mesh::interleaveVertexData(
    const std::vector<float>& positions,
    const std::vector<float>& normals,
    const std::vector<float>& texCoords,
    const std::vector<float>& tangents,
    const std::vector<float>& bitangents)
{

    
    // Calculate the number of positions
    this->vertexCount = positions.size() / 4;

    assert(normals.size() == vertexCount * 3);
    assert(texCoords.size() == vertexCount * 2);
    assert(tangents.size() == vertexCount * 3);
    assert(bitangents.size() == vertexCount * 3);

    
    // Each vertex has: 4 position + 3 normal + 2 texCoords + 3 tangent + 3 bitangent = 15 floats
    std::vector<float> interleavedData;
    interleavedData.reserve(vertexCount * 15);
    
    for (size_t i = 0; i < vertexCount; ++i) {
        // Position (x, y, z, w)
        interleavedData.push_back(positions[i * 4 + 0]);
        interleavedData.push_back(positions[i * 4 + 1]);
        interleavedData.push_back(positions[i * 4 + 2]);
        interleavedData.push_back(positions[i * 4 + 3]); // w component
        
        // Normal (x, y, z)
        interleavedData.push_back(normals[i * 3 + 0]);
        interleavedData.push_back(normals[i * 3 + 1]);
        interleavedData.push_back(normals[i * 3 + 2]);
        
        // Texture coordinates (u, v)
        interleavedData.push_back(texCoords[i * 2 + 0]);
        interleavedData.push_back(texCoords[i * 2 + 1]);
        
        // Tangent (x, y, z)
        interleavedData.push_back(tangents[i * 3 + 0]);
        interleavedData.push_back(tangents[i * 3 + 1]);
        interleavedData.push_back(tangents[i * 3 + 2]);
        
        // Bitangent (x, y, z)
        interleavedData.push_back(bitangents[i * 3 + 0]);
        interleavedData.push_back(bitangents[i * 3 + 1]);
        interleavedData.push_back(bitangents[i * 3 + 2]);
    }

    assert(interleavedData.size() == vertexCount * 15 && "Final interleaved buffer must be vertexCount * 15 floats");

    
    
    return interleavedData;
}

void Mesh::cleanUp() {  
    if (VAO != 0) {
        std::cout << "deleted VAO " << VAO << std::endl;
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }
    if (VBO != 0) {
        std::cout << "deleted VBO " << VBO << std::endl;
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }
    if (EBO != 0) {
        std::cout << "deleted EBO " << EBO << std::endl;
        glDeleteBuffers(1, &EBO);
        EBO = 0;
    }
    meshSetup = false;
}