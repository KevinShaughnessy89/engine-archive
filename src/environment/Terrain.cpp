#include "Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

    Terrain::Terrain(float width, float height, float scale) : width(width), height(height), scale(scale) {
    generateHeightMap();
    generateMesh();
}

void Terrain::generateHeightMap() {

    heightMap.resize(width, std::vector<float>(height, 0.0f));

    for (int z = 0; z < height; ++z) {
        for (int x = 0; x < width; ++x) {
            float xf = static_cast<float>(x) / width;
            float zf = static_cast<float>(z) / height;
            // Simple sine wave pattern
            float height = sin(xf * 3.14159f * 2) * 25.5f + 
                            sin(zf * 3.14159f * 2) * 12.5f;
            
            // Normalize height to 0-1 range
            
            heightMap[x][z] = height;
            std::cout << "height for " << x << ", " << z << " : " << heightMap[x][z] << std::endl;
        }
    }
}

void Terrain::generateMesh() {

    for (int z = 0; z < height; z++) {
        for (int x = 0; x < width; x++) {
            TVertex vertex;
            vertex.position.x = x * scale;
            vertex.position.y = getHeight(x,z);
            vertex.position.z = z * scale;
            vertices.push_back(vertex);
        }
    }

    /* 0  1  2  3
       4  5  6  7
       8  9 10 11
       12 13 14 15*/

    for (size_t z = 0; z < height - 1; ++z) {
        for (size_t x = 0; x < height - 1; ++x) {
            int topLeft = z * width + x;
            int topRight = topLeft + 1;
            int bottomLeft = (z + 1) * width + x;
            int bottomRight = bottomLeft + 1;

            // Triangle 1
            indices.push_back(topLeft);
            indices.push_back(bottomLeft);
            indices.push_back(topRight);

            // Triangle 2
            indices.push_back(topRight);
            indices.push_back(bottomLeft);
            indices.push_back(bottomRight);
        }
    }
}

float Terrain::getHeight(float x, float z) {
    return heightMap[x][z];
}

void Terrain::init() {
    for (const auto& vertex : vertices) {
            std::cout << "vertex : " << glm::to_string(vertex.position) << std::endl;
    }
    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(TVertex), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(size_t), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(TVertex), (void*)0);
    glEnableVertexAttribArray(0);

    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, sizeof(TVertex), (void*)offsetof(TVertex, texture));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0);

}

void Terrain::loadTexture(const char* texturePath) {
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

void Terrain::render(ShaderProgram* shader) {
    // Set uniforms
    glm::mat4 modelMatrix = glm::mat4(1.0f);
    shader->setMat4("model", modelMatrix);

    // Bind texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    shader->setInt("assetType", 1);
    //shader->setInt("groundPlane.texture", 0);

    // Draw ground plane
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}