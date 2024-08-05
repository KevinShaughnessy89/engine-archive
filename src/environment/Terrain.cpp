#include "Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

    Terrain::Terrain(float width, float height, float scale) : width(width), height(height), scale(scale) {
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
}

const float gridSpacing = 32.0f;  // Should match the value in perlin2D
std::vector<std::vector<glm::vec2>> Terrain::generateGradientVector() {
    int gradientWidth = static_cast<int>(std::ceil(width / gridSpacing)) + 1;
    int gradientHeight = static_cast<int>(std::ceil(height / gridSpacing)) + 1;
    
    std::vector<std::vector<glm::vec2>> gradients(gradientWidth, std::vector<glm::vec2>(gradientHeight));

    for (int z = 0; z < gradientHeight; z++) {
        for (int x = 0; x < gradientWidth; x++) {
            float theta = glm::linearRand(0.0f, glm::two_pi<float>());
            gradients[x][z] = glm::vec2(std::cos(theta), std::sin(theta));
        }
    }

    return gradients;
}

float Terrain::octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity) {

    float total = 0.0f;
    float frequency = 0.002f;
    float amplitude = 1.0f;
    float maxValue = 0.0f;
    std::vector<std::vector<glm::vec2>> gradients = generateGradientVector();

    for (int i = 0; i < octaves; i++) {
        total += (perlin2D(x * frequency, z * frequency, gradients) + 1) * 0.5f * amplitude;
        maxValue += amplitude;
        amplitude *= persistence;
        frequency *= lacunarity;
    }
    return total / maxValue;
}

void Terrain::generateHeightMap() {
    int octaves = 2;
    float persistence = 0.3f;
    float lacunarity = 2.0f;

    // Increase the size of the heightMap
    int newWidth = width * resolution;
    int newHeight = height * resolution;
    heightMap.resize(newWidth, std::vector<float>(newHeight, 0.0f));

    for (int z = 0; z < newHeight; ++z) {
        for (int x = 0; x < newWidth; ++x) {
            // Keep x and z as is, just divide by resolution to maintain the same overall scale
            float scaledX = static_cast<float>(x) / resolution;
            float scaledZ = static_cast<float>(z) / resolution;

            heightMap[x][z] = octavePerlin2D(scaledX, scaledZ, octaves, persistence, lacunarity) * scale;

            if (heightMap[x][z] > maxHeight) {
                maxHeight = heightMap[x][z];
            }
            if (heightMap[x][z] < minHeight) {
                minHeight = heightMap[x][z];
            }
        }
    }

    // Update width and height to new dimensions
    width = newWidth;
    height = newHeight;
}

void Terrain::generateMesh() {
    float tileCount = 10;
    int triangleCount = 100;
    float stepSize = 1.0f / triangleCount;

    // Generate vertices
    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            TVertex vertex;
            float normalizedX = x * stepSize;
            float normalizedZ = z * stepSize;
            vertex.position.x = normalizedX * width;
            vertex.position.z = normalizedZ * height;
            vertex.position.y = heightMapAt(normalizedX * (width - 1), normalizedZ * (height - 1));
            vertex.texture = glm::vec2(
                normalizedX * tileCount,
                normalizedZ * tileCount
            );
            vertices.push_back(vertex);
        }
    }

    // Generate indices
    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            int topLeft = z * (triangleCount + 1) + x;
            int topRight = topLeft + 1;
            int bottomLeft = (z + 1) * (triangleCount + 1) + x;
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

float Terrain::heightMapAt(float x, float z) {
    return heightMap[x][z];
}

float Terrain::smoothstep(float t) {
    return t * t * (3 - 2 * t);
} 

float Terrain::lerp(float a, float b, float t) {
    return a + t * (b - a);
}

float Terrain::perlin2D(float x, float z, const std::vector<std::vector<glm::vec2>>& gradients) {
    // Calculate grid coordinates
    int gridX = static_cast<int>(std::floor(x / gridSpacing));
    int gridZ = static_cast<int>(std::floor(z / gridSpacing));

    // Calculate local coordinates within the grid cell
    float localX = std::fmod(x, gridSpacing);
    float localZ = std::fmod(z, gridSpacing);

    // Normalize local coordinates to [0, 1] range
    float fracX = localX / gridSpacing;
    float fracZ = localZ / gridSpacing;

    // Calculate grid points
    int x0 = gridX;
    int x1 = gridX + 1;
    int z0 = gridZ;
    int z1 = gridZ + 1;

    // Ensure we're within bounds
    x0 = std::clamp(x0, 0, static_cast<int>(gradients.size()) - 2);
    z0 = std::clamp(z0, 0, static_cast<int>(gradients[0].size()) - 2);
    x1 = std::clamp(x1, 0, static_cast<int>(gradients.size()) - 1);
    z1 = std::clamp(z1, 0, static_cast<int>(gradients[0].size()) - 1);

    // Calculate dot products
    float n00 = dotProductGradientDistance(x0, z0, fracX, fracZ, gradients);
    float n10 = dotProductGradientDistance(x1, z0, fracX, fracZ, gradients);
    float n01 = dotProductGradientDistance(x0, z1, fracX, fracZ, gradients);
    float n11 = dotProductGradientDistance(x1, z1, fracX, fracZ, gradients);

    // Interpolate
    float nx0 = lerp(n00, n10, smoothstep(fracX));
    float nx1 = lerp(n01, n11, smoothstep(fracX));

    return lerp(nx0, nx1, smoothstep(fracZ));
}

float Terrain::dotProductGradientDistance(int ix, int iz, float x, float z, const std::vector<std::vector<glm::vec2>>& gradients) {
    return (x * gradients[ix][iz].x + z * gradients[ix][iz].y);
}


float Terrain::getWorldHeight(float cameraX, float cameraZ) {
    float mapX = cameraX / (1/100.0f * width) * resolution;
    float mapZ = cameraZ / (1/100.0f * width) * resolution;
 
    int x1 = static_cast<int>(floor(mapX));
    int z1 = static_cast<int>(floor(mapZ));
    int x2 = x1 + 1;
    int z2 = z1 + 1;

    float fracX = mapX - floor(mapX);
    float fracZ = mapZ - floor(mapZ);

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

    float h1 = h11 * (1 - fracX) + h21 * fracX; // interpolate between z1(x1) and z1(x2)
    float h2 = h12 * (1 - fracX) + h22 * fracX; // interpolate between z2(x1) and z2(c2)
    float cameraHeight = h1 * (1 - fracZ) + h2 * fracZ;

    // std::cout << "fracX: " << fracX << ", fracZ: " << fracZ << std::endl;
    // std::cout << "Camera pos: (" << cameraX << ", " << cameraZ << ")" << std::endl;
    // std::cout << "Grid coords: (" << x1 << ", " << z1 << ") to (" << x2 << ", " << z2 << ")" << std::endl;
    // std::cout << "Heights: " << h11 << ", " << h21 << ", " << h12 << ", " << h22 << std::endl;
    // std::cout << "Interpolated height: " << cameraHeight << std::endl;


    return cameraHeight; // interpolate for z between z0 and z1;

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

    generateHeightMap();
    laplacianSmooth(10, 0.50f);
    generateMesh();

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
    glBindVertexArray(0);
}

void Terrain::render(ShaderProgram* shader) {
    
    shader->use();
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
     shader->setInt("terrainTexture", 0);
    
    // Draw ground plane
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLES, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
}

void Terrain::laplacianSmooth(int iterations, float lambda) {
    int rows = heightMap.size();
    int cols = heightMap[0].size();
    std::vector<std::vector<float>> smoothed = heightMap;

    for (int iter = 0; iter < iterations; iter++) {
        for (int i = 1; i < rows - 1; i++) {
            for (int j = 1; j < cols - 1; j++) {
                double neighborAverage = (smoothed[i-1][j] + smoothed[i+1][j] + smoothed[i][j-1] + smoothed[i][j+1]) / 4.0;
                heightMap[i][j] += lambda * (neighborAverage - smoothed[i][j]);
            } 
        }
        smoothed = heightMap;
    }
}