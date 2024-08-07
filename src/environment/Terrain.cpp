#include "Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"

    Terrain::Terrain(float width, float height, float scale) : width(width), height(height), scale(scale) {
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
    initPermutationTable();
}

const float gridSpacing = 32.0f;  // Should match the value in perlin2D


void Terrain::initPermutationTable() {
    // Initialize with values 0-255
    std::iota(perm.begin(), perm.begin() + PERM_SIZE, 0);
    
    // Shuffle the first 256 elements
    std::random_device rd;
    std::mt19937 g(rd());
    std::shuffle(perm.begin(), perm.begin() + PERM_SIZE, g);
    
    // Duplicate the array
    std::copy_n(perm.begin(), PERM_SIZE, perm.begin() + PERM_SIZE);
}

float Terrain::octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity) {

    float total = 0.0f;
    float frequency = 1.1f; // good for a small range around 1
    float amplitude = 10.0f;
    float maxValue = 0.0f;

    for (int i = 0; i < octaves; i++) {
        total += (bicubicNoise(x * frequency, z * frequency) * 0.5 + 0.5f) * amplitude * scale;
        maxValue += amplitude;  
        amplitude *= persistence;
        frequency *= lacunarity;
    }
    return total / maxValue;
}

void Terrain::generateHeightMap() {
    int octaves = 6; // 5 or 6 (five flatter than 6)
    float persistence = 0.5f;
    float lacunarity = 0.5f; // best to keep below 1
    float noiseScale = 1.0f;  // Adjust this to change the "zoom" level of the noise    // Increase the size of the heightMap
    int newWidth = width * resolution;
    int newHeight = height * resolution;
    heightMap.resize(newWidth, std::vector<float>(newHeight, 0.0f));

    for (int z = 0; z < newHeight; ++z) {
        for (int x = 0; x < newWidth; ++x) {
            // Keep x and z as is, just divide by resolution to maintain the same overall scale
            float scaledX = static_cast<float>(x) / resolution * noiseScale;
            float scaledZ = static_cast<float>(z) / resolution * noiseScale;

            // std::cout << "Generating height for point (" << x << ", " << z << "):" << std::endl;
            // std::cout << "  scaledX: " << scaledX << ", scaledZ: " << scaledZ << std::endl;
            // std::cout << "  octaves: " << octaves << ", persistence: " << persistence << ", lacunarity: " << lacunarity << std::endl;
            // std::cout << "  scale: " << scale << std::endl;

            float noiseValue = octavePerlin2D(scaledX, scaledZ, octaves, persistence, lacunarity) * scale;
            // std::cout << "  Raw noise value: " << noiseValue << std::endl;

            float scaledNoiseValue = noiseValue * scale;
            // std::cout << "  Scaled noise value: " << scaledNoiseValue << std::endl;

            heightMap[x][z] = scaledNoiseValue;
            //std::cout << "  Final height value: " << heightMap[x][z] << std::endl;
            // std::cout << std::endl;  // Add a blank line for readability between points
            // std::cout << "height: " << heightMap[x][z] << std::endl;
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
    int triangleCount = 150; // bad name should be maybe gridResolution. Currently creates triangleCount^2 number of vertices
    float stepSize = 1.0f / triangleCount;

    // Generate vertices
    for (int z = 0; z <= triangleCount; z++) {
        for (int x = 0; x <= triangleCount; x++) {
            float normalizedX = x * stepSize;
            float normalizedZ = z * stepSize;
            float posX = normalizedX * width;
            float posZ = normalizedZ * height;
            float posY = heightMapAt(normalizedX * (width - 1), normalizedZ * (height - 1));
            glm::vec3 vertex = glm::vec3(posX, posY, posZ);
            vertices.push_back(vertex);
        }
    }

    // Generate triangles
    int gridSize = triangleCount + 1;
    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            Triangle triangle;
            triangle.vertices[0] = vertices[z * gridSize + x];
            triangle.vertices[1] = vertices[z * gridSize + (x + 1)];
            triangle.vertices[2] = vertices[(z + 1) * gridSize + x];
            triangles.push_back(triangle);
            
        }
    }

    std::cout << "triangles: " << triangles.size() << std::endl; 
    
        for (unsigned int z = 0; z < triangleCount; ++z) {
            for (unsigned int x = 0; x < triangleCount; ++x) {
                indices.push_back(z * (triangleCount + 1) + x);
                indices.push_back((z + 1) * (triangleCount + 1) + x);
            }
            
            // Add degenerate triangles if not the last row
            if (z < triangleCount - 1) {
                indices.push_back((z + 1) * (triangleCount + 1) + triangleCount);
                indices.push_back((z + 1) * (triangleCount + 1));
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

// optimized approach to producing gradients. Uses bitwise operations to create
// psuedo random gradients without direction vectors.
float Terrain::grad(int hash, float x, float y, float z) const {
    int h = hash & 15;
  
    float grad;
    if (h < 8) {
        grad = x;
    } else {
        grad = y;
    }

    if (h & 1) grad = -grad;

    if (h & 2) {
        grad += (h < 4) ? y : x;
    } else {
        grad += z;
    }

    return grad;
}

float Terrain::bicubicNoise(float x, float z) const {
    int x0 = std::floor(x);
    int z0 = std::floor(z);
    float dx = x - x0;
    float dz = z - z0;

    float values[4][4];
    for (int i = -1; i < 3; i++) {
        for (int j = -1; j < 3; j++) {
            int X = (x0 + i) & 255;  
            int Z = (z0 + j) & 255;
            int A = perm[X] + Z;
            int B = perm[X + 1] + Z;
            int hash = perm[B];  // You might use perm[A] or combine A and B, depending on your exact implementation

            values[i+1][j+1] = grad(hash, x - (x0 + i), z - (z0 + j), 0);
        }
    }

    return bicubicInterpolateHelper(values, dx, dz);
}

float Terrain::bicubicInterpolateHelper(float p[4][4], float x, float y) const {
    float a0, a1, a2, a3;
    float x2 = x * x;
    float x3 = x2 * x;

    a0 = p[1][0] - p[1][1] - p[1][2] + p[1][3];
    a1 = p[1][1] - p[1][0] - a0;
    a2 = p[1][2] - p[1][0];
    a3 = p[1][0];

    float c0 = a0*x3 + a1*x2 + a2*x + a3;

    a0 = p[2][0] - p[2][1] - p[2][2] + p[2][3];
    a1 = p[2][1] - p[2][0] - a0;
    a2 = p[2][2] - p[2][0];
    a3 = p[2][0];

    float c1 = a0*x3 + a1*x2 + a2*x + a3;

    a0 = p[3][0] - p[3][1] - p[3][2] + p[3][3];
    a1 = p[3][1] - p[3][0] - a0;
    a2 = p[3][2] - p[3][0];
    a3 = p[3][0];

    float c2 = a0*x3 + a1*x2 + a2*x + a3;

    a0 = p[0][0] - p[0][1] - p[0][2] + p[0][3];
    a1 = p[0][1] - p[0][0] - a0;
    a2 = p[0][2] - p[0][0];
    a3 = p[0][0];

    float c3 = a0*x3 + a1*x2 + a2*x + a3;

    float y2 = y * y;
    float y3 = y2 * y;

    a0 = c0 - c1 - c2 + c3;
    a1 = c1 - c0 - a0;
    a2 = c2 - c0;
    a3 = c0;

    return a0*y3 + a1*y2 + a2*y + a3;
}

float Terrain::perlin2D(float x, float z) {
    int X = static_cast<int>(std::floor(x)) & 255;
    int Z = static_cast<int>(std::floor(z)) & 255;

    x -= std::floor(x);
    z -= std::floor(z);

    float u = smoothstep(x);
    float w = smoothstep(z);

    int A = perm[X] + Z;
    int B = perm[X + 1] + Z;

    float g1 = grad(perm[A & 255], x, 0, z);
    float g2 = grad(perm[B & 255], x-1, 0, z);
    float g3 = grad(perm[(A+1) & 255], x, 0, z-1);
    float g4 = grad(perm[(B+1) & 255], x-1, 0, z-1);


    float l1 = lerp(g1, g2, u);
    float l2 = lerp(g3, g4, u);

    float result = lerp(l1, l2, w);

    return result;
}

float cubicInterpolate(float p0, float p1, float p2, float p3, float t) {
    float a0 = p3 - p2 - p0 + p1;
    float a1 = p0 - p1 - a0;
    float a2 = p2 - p0;
    float a3 = p1;
    return a0 * t * t * t + a1 * t * t + a2 * t + a3;
}

float Terrain::getWorldHeight(float x, float z) {
    int x0 = std::floor(x);
    int z0 = std::floor(z);
    float dx = x - x0;
    float dz = z - z0;

    
    //Clamp to heightmap bounds
    x0 = std::clamp(x0, 0, static_cast<int>(width) - 4);
    z0 = std::clamp(z0, 0, static_cast<int>(height) - 4);

    float y00 = heightMapAt(x0, z0);
    float y10 = heightMapAt(x0 + 1, z0);
    float y20 = heightMapAt(x0 + 2, z0);
    float y30 = heightMapAt(x0 + 3, z0);

    float y01 = heightMapAt(x0, z0 + 1);
    float y11 = heightMapAt(x0 + 1, z0 + 1);
    float y21 = heightMapAt(x0 + 2, z0 + 1);
    float y31 = heightMapAt(x0 + 3, z0 + 1);

    float y0 = cubicInterpolate(y00, y10, y20, y30, dx);
    float y1 = cubicInterpolate(y01, y11, y21, y31, dx);

    return lerp(y0, y1, dz);  // We can use lerp here for simplicity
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
    generateHeightMap();
    laplacianSmooth(25, 0.50f); 
    generateMesh();

    glGenVertexArrays(1, &VAO);
    glGenBuffers(1, &VBO);
    glGenBuffers(1, &EBO);

    glBindVertexArray(VAO);

    glBindBuffer(GL_ARRAY_BUFFER, VBO);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(glm::vec3), vertices.data(), GL_STATIC_DRAW);
    
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, EBO);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(size_t), indices.data(), GL_STATIC_DRAW);

    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(glm::vec3), (void*)0);
    glEnableVertexAttribArray(0);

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
    // Set shader
    shader->use();
    // Set uniforms
    shader->setMat4("model", glm::mat4(1.0f));
    // Bind texture
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, textureID);
     shader->setInt("terrainTexture", 0);
    //  glPolygonMode(GL_FRONT_AND_BACK, GL_LINE);
    // Draw ground plane
    glBindVertexArray(VAO);
    glDrawElements(GL_TRIANGLE_STRIP, indices.size(), GL_UNSIGNED_INT, 0);
    glBindVertexArray(0);
    //  glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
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