#include "GroundPlane.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

GroundPlane::GroundPlane(const char* texturePath, float size, float xOffset, float yOffset, float zOffset) {
    this->texturePath = texturePath;
    this->modelMatrix = glm::translate(glm::mat4(1.0), glm::vec3(xOffset, yOffset, zOffset));
    this->size = size;
    type = AssetType::GroundPlane;
    this->boundingVolume = Plane(
        glm::vec3(0, -yOffset, 0),
        glm::vec3(1.0f, -yOffset, 0.0f),
        glm::vec3(0.0, -yOffset, 1.0f)
    );
}

void GroundPlane::init() {

    float textureRepeat = 100.0f;  // Adjust as needed

    vertices = {
        GroundVertex{glm::vec3(-size, 0.0f,  size), glm::vec2(0.0f, textureRepeat)},
        GroundVertex{glm::vec3( size, 0.0f,  size), glm::vec2(textureRepeat, textureRepeat)},
        GroundVertex{glm::vec3( size, 0.0f, -size), glm::vec2(textureRepeat, 0.0f)},
        GroundVertex{glm::vec3(-size, 0.0f, -size), glm::vec2(0.0f, 0.0f)}
    };

    indices = {0, 1, 2, 2, 1, 3};

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(GroundVertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(GroundVertex), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(GroundVertex), (void*)offsetof(GroundVertex, texture));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

    loadTexture(texturePath);
    std::cout << "init ground plane complete." << std::endl;
}

void GroundPlane::loadTexture(const char* texturePath) {
    glGenTextures(1, &textureID);
    glBindTexture(GL_TEXTURE_2D, textureID);

    // Set texture wrapping and filtering options
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR_MIPMAP_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameterf(GL_TEXTURE_2D, GL_TEXTURE_LOD_BIAS, -2.0f);

    // Load image
    int width, height, nrChannels;
    unsigned char* data = stbi_load(texturePath, &width, &height, &nrChannels, 0);
    if (data) {
        GLenum format = nrChannels == 4 ? GL_RGBA : GL_RGB;
        glTexImage2D(GL_TEXTURE_2D, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE, data);
        glGenerateMipmap(GL_TEXTURE_2D);
    } else {
        std::cout << "Failed to load texture" << std::endl;
    }
    stbi_image_free(data);
}

void GroundPlane::draw(ShaderProgram* shader) {
    // Set uniforms
    shader->setMat4("model", modelMatrix);

    // Bind texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    shader->setInt("assetType", 1);
    shader->setInt("groundPlane.texture", 0);

    // Draw ground plane
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, 6, GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}