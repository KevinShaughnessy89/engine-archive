#include "Mesh.hpp"
#include "rendering/Texture.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/TextureManager.hpp"
#include "core/Core.hpp"

Mesh::~Mesh() {
    cleanUp();
}

Mesh::Mesh() :
    VAO(0), 
    VBO(0), 
    EBO(0), 
    meshSetup(false), 
    shader(nullptr) {}

Mesh::Mesh(
    std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, std::vector<Texture*> textures, ShaderProgram* shader) 
 : vertices(vertices), indices(indices), textures(textures), shader(shader) {
    if (std::any_of(textures.begin(), textures.end(), [](Texture* t) {
        return t == nullptr;
    })) {
        std::cout << "Warning: texture is null or textures vector is empty." << std::endl;
    } else {
        setupMesh();
    }
 }

Mesh::Mesh(std::vector<MeshVertex> vertices, std::vector<unsigned int> indices, Texture* texture, ShaderProgram* shader)
 : vertices(vertices), indices(indices), shader(shader) {
    this->textures.push_back(texture);
    std::cout << "Mesh created with single texture: " << texture->name << std::endl;
    setupMesh();
}

Mesh::Mesh(std::vector<MeshVertex> vertices, ShaderProgram* shader)
 : vertices(vertices), shader(shader) {
    setupMesh();
}

void Mesh::addVertex(glm::vec3 position, glm::vec3 normal, glm::vec2 texCoords, glm::vec3 tangent, glm::vec3 bitangent) {
    vertices.emplace_back(
        glm::vec4(position, 1.0f), normal, texCoords, tangent, bitangent
    );
    meshSetup = false;
}

void Mesh::addIndices(const std::vector<unsigned int>& newIndices) {
    indices = newIndices;
    meshSetup = false;
}

void Mesh::addVertexAttribute(GLuint index, GLint size, GLenum type, GLboolean normalized, GLsizei stride, const void* pointer) {
    VertexAttribute attribute = {
        index,
        size,
        type,
        normalized,
        stride,
        pointer
    };
    attributes.push_back(attribute);
    meshSetup = false;
}

void Mesh::setTexture(std::string textureName, std::string uniform) {
    Texture* texture = Textures.getTexture(textureName);
    texture->setUniform(uniform);
    textures.push_back(texture);
    meshSetup = false;
}

void Mesh::setShader(ShaderProgram* shader) {
    this->shader = shader;
}

void Mesh::setQuad(ShaderProgram* shader) {
    this->shader = shader;
    addVertex(glm::vec3(-1.0f,  1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(0.0f, 1.0f), glm::vec3(0.0f), glm::vec3(0.0f));
    addVertex(glm::vec3(1.0f,  1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(1.0f, 1.0f), glm::vec3(0.0f), glm::vec3(0.0f));
    addVertex(glm::vec3(1.0f, -1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(1.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f));
    addVertex(glm::vec3( -1.0f, -1.0f, 0.0f), glm::vec3(0.0f), glm::vec2(0.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f));

    static std::vector<unsigned int> quadIndices = {
        0, 1, 2,   // first triangle
        2, 3, 0    // second triangle
    };
    addIndices(quadIndices);

    setupMesh();
    meshSetup = true;
}

void Mesh::setupMesh() {
    cleanUp();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    
    glBindVertexArray(VAO);
    
    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(MeshVertex), vertices.data(), GL_STATIC_DRAW);

    if (!indices.empty()) {
        glGenBuffers(1, &EBO);
        glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
        glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);
    }

        // position coords
        glEnableVertexAttribArray(0);
        glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex),(void*)offsetof(MeshVertex, position));
        
        // vertex normals
        glEnableVertexAttribArray(1);
        glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), (void*)offsetof(MeshVertex, normal));
        
        // vertex texture coords
        glEnableVertexAttribArray(2);
        glVertexAttribPointer(2, 2, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), (void*)offsetof(MeshVertex, texCoords));

        // tangent coords
        glEnableVertexAttribArray(3);
        glVertexAttribPointer(3, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), (void*)offsetof(MeshVertex, tangent));
        
        // bitangent coords
        glEnableVertexAttribArray(4);
        glVertexAttribPointer(4, 3, GL_FLOAT, GL_FALSE, sizeof(MeshVertex), (void*)offsetof(MeshVertex, bitangent));
    
    // } else {
    //     for (const auto& attrib : attributes) {
    //         glEnableVertexAttribArray(attrib.index);
    //         glVertexAttribPointer(
    //             attrib.index, attrib.size, attrib.type, attrib.normalized, attrib.stride, attrib.pointer
    //         );
    //     }
    // }

    glBindBuffer(GL_ARRAY_BUFFER, 0);
    glBindVertexArray(0);

    meshSetup = true;
}

void Mesh::render() {
    if (meshSetup && shader != nullptr) {

        shader->use();
        std::cout << "Rendering mesh..." << std::endl;
        // bind appropriate textures
        for(unsigned int i = 0; i < textures.size(); i++) {
            textures[i]->bindTexture(shader, i);
        }
        
        glBindVertexArray(VAO);

        if (indices.size() > 0) {
            glDrawElements(GL_TRIANGLES, static_cast<unsigned int>(indices.size()), GL_UNSIGNED_INT, 0);
        } else {
            glDrawArrays(GL_TRIANGLES, 0, vertices.size());
        }

        glBindVertexArray(0);
        glActiveTexture(GL_TEXTURE0);

    } else {
        std::cerr << "Attempting to render uninitialized mesh." << std::endl;
    }
}

void Mesh::cleanUp() {
    if (VAO != 0) {
        glDeleteVertexArrays(1, &VAO);
        VAO = 0;
    }
    if (VBO != 0) {
        glDeleteBuffers(1, &VBO);
        VBO = 0;
    }
    if (EBO != 0) {
        glDeleteBuffers(1, &EBO);
        EBO = 0;
    }
    meshSetup = false;
}