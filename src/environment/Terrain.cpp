#include "Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

    Terrain::Terrain(float width, float height, float scale) : width(width), height(height), scale(scale) {
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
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
            float mapHeight = sin(xf * 3.14159f * 2) * 500.5f + 
                            sin(zf * 3.14159f * 2) * 12.5f;
            
            // Normalize height to 0-1 range
            
            heightMap[x][z] = mapHeight;
            if (mapHeight > this->maxHeight) {
                this->maxHeight = mapHeight;
            }
            if (mapHeight < this->minHeight) {
                this->minHeight = mapHeight;
            }
        }
    }
}

void Terrain::generateMesh() {
    float tileCount = 10;
    for (int z = 0; z < height; z++) {
        for (int x = 0; x < width; x++) {
            TVertex vertex;
            vertex.position.x = x * scale;
            vertex.position.y = getHeight(x,z);
            vertex.position.z = z * scale;
            vertex.texture = glm::vec2(
                static_cast<float>(x) / (width / tileCount),
                static_cast<float>(z) / (height / tileCount));
            vertices.push_back(vertex);
            std::cout << "texture: " << glm::to_string(vertex.texture) << std::endl;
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

float Terrain::getCameraHeight(float cameraX, float cameraZ) {
    float fracX = cameraX / scale - floor(cameraX / scale);
    float fracZ = cameraZ / scale - floor(cameraZ / scale);

    int x1 = static_cast<int>(floor(cameraX / scale));
    int z1 = static_cast<int>(floor(cameraZ / scale));
    int x2 = x1 + 1;
    int z2 = z1 + 1;

    // Clamp to heightmap bounds
    x1 = std::clamp(x1, 0, static_cast<int>(width) - 1);
    z1 = std::clamp(z1, 0, static_cast<int>(height) - 1);
    x2 = std::clamp(x2, 0, static_cast<int>(width) - 1);
    z2 = std::clamp(z2, 0, static_cast<int>(height) - 1);

    // Bilinear interpolation
    float h11 = heightMap[x1][z1];
    float h21 = heightMap[x2][z1];
    float h12 = heightMap[x1][z2];
    float h22 = heightMap[x2][z2];

    float h1 = h11 * (1 - fracX) + h21 * fracX; // interpolate at z0(x0)
    float h2 = h12 * (1 - fracX) + h22 * fracX; // interpolate at z1(x1)

    return (h1 * (1 - fracZ) + h2 * fracZ); // interpolate for z between z0 and z1;
}

float Terrain::getMapHeight() {
    return height;
}

float Terrain::getMapWidth() {
    return width;
}

float Terrain::getScale() {
    return scale;
}

void Terrain::init(const char* texturePath) {
    // for (const auto& vertex : vertices) {
    //         std::cout << "vertex : " << glm::to_string(vertex.position) << std::endl;
    // }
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

    loadTexture(texturePath);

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
    shader->setFloat("maxHeight", this->maxHeight);
    shader->setFloat("minHeight", this->minHeight);
    shader->setVec3("highColor", glm::vec3(0.2f, 0.29f, 0.18f));
    shader->setVec3("lowColor", glm::vec3(0.8f, 0.8f, 0.7f));

    // Bind texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
    shader->setInt("assetType", 1);
    shader->setInt("terrain.texture", 0);
    
    // Draw ground plane
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}