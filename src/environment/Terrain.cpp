#include "Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"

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

            float noiseValue = octavePerlin2D(scaledX, scaledZ, octaves, persistence, lacunarity) * scale;

            float scaledNoiseValue = noiseValue * scale;
            // std::cout << "  Scaled noise value: " << scaledNoiseValue << std::endl;

            heightMap[x][z] = scaledNoiseValue;
            if (scaledNoiseValue > 50) {
                std::cout << "Generating height for point (" << x << ", " << z << "):" << std::endl;
                std::cout << "  scaledX: " << scaledX << ", scaledZ: " << scaledZ << std::endl;
                std::cout << "  octaves: " << octaves << ", persistence: " << persistence << ", lacunarity: " << lacunarity << std::endl;
                std::cout << "  scale: " << scale << std::endl;
                std::cout << "  Raw noise value: " << noiseValue << std::endl;
                std::cout << "  Final height value: " << heightMap[x][z] << std::endl;

            }
            // std::cout << "  Final height value: " << heightMap[x][z] << std::endl;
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
    
    this->meshGrid = new Grid(8, glm::vec2(0.0f, 0.0f), glm::vec2(width,height), vertices);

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

Terrain::Grid::Grid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax, std::vector<glm::vec3> vertices) :
    gridSize(gridSize),
    worldMin(worldMin),
    worldMax(worldMax) {
        gridWidth = static_cast<int>((worldMax.x - worldMin.x) / gridSize);
        gridDepth = static_cast<int>((worldMax.y - worldMin.y) / gridSize);
        grid.resize(gridWidth, std::vector<GridCell>(gridDepth));
        
    std::cout << " gridWidth: " << gridWidth << " gridDepth: " << gridDepth << std::endl;

    HEIGHTMAP_RESOLUTION_CAMERA = 1;
    
    for (int x = 0; x < gridWidth; ++x) {
        for (int y = 0; y < gridDepth; ++y) {
            grid[x][y].minCoord = worldMin + glm::vec2(x * gridSize, y * gridSize);
            grid[x][y].maxCoord = grid[x][y].minCoord + glm::vec2(gridSize, gridSize);
        }
    }

    // Generate triangles
    int trianglesPerGrid = 150;
    int triangleGridSize = trianglesPerGrid + 1;
    for (int z = 0; z < triangleGridSize; z++) {
        for (int x = 0; x < triangleGridSize; x++) {
            Triangle triangle;
            triangle.vertices[0] = vertices[z * triangleGridSize + x];
            triangle.vertices[1] = vertices[z * triangleGridSize + (x + 1)];
            triangle.vertices[2] = vertices[(z + 1) * triangleGridSize + x];
            glm::vec2 minPoint(triangle.vertices[0].x, triangle.vertices[0].z);
            glm::vec2 maxPoint(triangle.vertices[0].x, triangle.vertices[0].z);
            // Check other vertices
            for (int i = 1; i < 3; ++i) {
                // Update min point
                minPoint.x = std::min(minPoint.x, triangle.vertices[i].x);
                minPoint.y = std::min(minPoint.y, triangle.vertices[i].z);

                // Update max point
                maxPoint.x = std::max(maxPoint.x, triangle.vertices[i].x);
                maxPoint.y = std::max(maxPoint.y, triangle.vertices[i].z);
            }
            
            triangle.max[0] = maxPoint.x;
            triangle.max[1] = maxPoint.y;
            triangle.min[0] = minPoint.x;
            triangle.min[1] = minPoint.y;
            if (triangle.max[0] >
             0 - Config::EPSILON && triangle.max[1] > 0 - Config::EPSILON && triangle.min[0] > 0 - Config::EPSILON 
            && triangle.min[1] > 0 - Config::EPSILON) {
                insertTriangle(triangle);  
            }
            // std::cout << "triMin: (" << triangle.min[0] << ", " << triangle.min[1] << "triMax: (" << triangle.max[0] << ", " << triangle.max[1] << std::endl;

        }
    }

    generateCollisionHeightMap();

    // for (int x = 0; x < gridWidth; x++) {
    //     for (int z = 0; z < gridDepth; z++) {
    //         int i = 0;
            // std::cout << "for grid (" << x << ", " << z << ") triangles:" << grid[x][z].triangles.size() << std::endl;
            // std::cout << "minCoord: " << grid[x][z].minCoord.x << " " << grid[x][z].minCoord.y << " maxCoord: " << grid[x][z].maxCoord.x <<  " " << grid[x][z].maxCoord.y << std::endl;
            // for (const auto& triangle : grid[x][z].triangles) {
            //     i++;
            //     std::cout << "triangle " << i << std::endl;
            //     std::cout << "vertex 1:" <<  glm::to_string(triangle.vertices[0]) << std::endl;
            //     std::cout << "vertex 2:" <<  glm::to_string(triangle.vertices[1]) << std::endl;
            //     std::cout << "vertex 3:" <<  glm::to_string(triangle.vertices[2]) << std::endl;
            // }
    //     }
    // }
}

void Terrain::Grid::insertTriangle(const Triangle& triangle) {
            //    std::cout << "triangle" << std::endl;
            //     std::cout << "vertex 1:" <<  glm::to_string(triangle.vertices[0]) << std::endl;
            //     std::cout << "vertex 2:" <<  glm::to_string(triangle.vertices[1]) << std::endl;
            //     std::cout << "vertex 3:" <<  glm::to_string(triangle.vertices[2]) << std::endl;
                
    // Convert world coordinates to grid indices
    int minGridX = static_cast<int>((triangle.min[0] - worldMin.x) / gridSize);
    int minGridZ = static_cast<int>((triangle.min[1] - worldMin.y) / gridSize);
    int maxGridX = static_cast<int>((triangle.max[0] - worldMin.x) / gridSize);
    int maxGridZ = static_cast<int>((triangle.max[1] - worldMin.y) / gridSize);

    // Clamp grid indices to valid range
    minGridX = std::max(0, std::min(minGridX, gridWidth - 1));
    minGridZ = std::max(0, std::min(minGridZ, gridDepth - 1));
    maxGridX = std::max(0, std::min(maxGridX, gridWidth - 1));
    maxGridZ = std::max(0, std::min(maxGridZ, gridDepth - 1));
    // std::cout << "minX: " << minGridX << ", minZ: " << minGridZ << ", maxX: " << maxGridX << ", maxZ: " << maxGridZ << std::endl;

    // Insert triangle into grid cells
    for (int x = minGridX; x <= maxGridX; ++x) {
        for (int z = minGridZ; z <= maxGridZ; ++z) {
            // std::cout << "inserted triangle:" << std::endl;
            // std::cout << "vertex 1:" <<  glm::to_string(triangle.vertices[0]) << std::endl;
            // std::cout << "vertex 2:" <<  glm::to_string(triangle.vertices[1]) << std::endl;
            // std::cout << "vertex 3:" <<  glm::to_string(triangle.vertices[2]) << std::endl;

            grid[x][z].triangles.push_back(triangle);
        }
    }    
}

std::vector<Triangle> Terrain::Grid::getTrianglesInArea(const glm::vec2& worldMin, const glm::vec2& worldMax) {
    std::vector<Triangle> result;
    std::unordered_set<Triangle*> uniqueTriangles;

    // Convert world coordinates to grid indices and clamp to grid bounds
    int minGridX = std::max(0, std::min(static_cast<int>((worldMin.x - this->worldMin.x) / gridSize), gridWidth - 1));
    int minGridY = std::max(0, std::min(static_cast<int>((worldMin.y - this->worldMin.y) / gridSize), gridDepth - 1));
    int maxGridX = std::max(0, std::min(static_cast<int>((worldMax.x - this->worldMin.x) / gridSize), gridWidth - 1));
    int maxGridY = std::max(0, std::min(static_cast<int>((worldMax.y - this->worldMin.y) / gridSize), gridDepth - 1));

    // Collect unique triangles from the grid cells
    for (int x = minGridX; x <= maxGridX; ++x) {
        for (int y = minGridY; y <= maxGridY; ++y) {
            for (auto& triangle : grid[x][y].triangles) {
                uniqueTriangles.insert(&triangle);
            }
        }
    }

    // Convert unique pointers back to triangles
    result.reserve(uniqueTriangles.size());
    for (const auto* trianglePtr : uniqueTriangles) {
        result.push_back(*trianglePtr);
    }

    return result;
}

// Add these debug functions to your Terrain::Grid class

void Terrain::Grid::debugPrintHeightmapSection(int startX, int startZ, int width, int height) {
    std::cout << "Heightmap section from (" << startX << ", " << startZ << ") to ("
              << startX + width - 1 << ", " << startZ + height - 1 << "):" << std::endl;
    for (int z = startZ; z < startZ + height && z < cameraHeightMap.size(); ++z) {
        for (int x = startX; x < startX + width && x < cameraHeightMap[z].size(); ++x) {
            std::cout << std::setw(8) << std::fixed << std::setprecision(2) << cameraHeightMap[z][x] << " ";
        }
        std::cout << std::endl;
    }
}

void Terrain::Grid::debugRayIntersection(const Ray& ray, const Triangle& triangle, bool intersects, float distance) {
    std::cout << "Ray origin: " << glm::to_string(ray.origin) << std::endl;
    std::cout << "Ray direction: " << glm::to_string(ray.direction) << std::endl;
    std::cout << "Triangle vertices: " << std::endl;
    std::cout << "  " << glm::to_string(triangle.vertices[0]) << std::endl;
    std::cout << "  " << glm::to_string(triangle.vertices[1]) << std::endl;
    std::cout << "  " << glm::to_string(triangle.vertices[2]) << std::endl;
    std::cout << "Intersects: " << (intersects ? "Yes" : "No") << std::endl;
    if (intersects) {
        std::cout << "Distance: " << distance << std::endl;
    }
    std::cout << std::endl;
}

// Modify the generateCollisionHeightMap function to include more debugging:

void Terrain::Grid::generateCollisionHeightMap() {
    const float MAX_HEIGHT = 50.0f; // Adjust this based on your terrain's maximum height
    const float EPSILON = 1e-6f;

    int heightmapWidth = gridWidth * gridSize * HEIGHTMAP_RESOLUTION_CAMERA;
    int heightmapDepth = gridDepth * gridSize * HEIGHTMAP_RESOLUTION_CAMERA;
    // std::cout << "heightmap width: " << heightmapWidth << " heightmap depth: " << heightmapDepth << std::endl;

    cameraHeightMap.resize(heightmapDepth, 
                           std::vector<float>(heightmapWidth, -std::numeric_limits<float>::max()));

    for (int gridZ = 0; gridZ < gridDepth; ++gridZ) {
        for (int gridX = 0; gridX < gridWidth; ++gridX) {
            glm::vec2 cellMin(gridX * gridSize, gridZ * gridSize);
            glm::vec2 cellMax((gridX + 1) * gridSize, (gridZ + 1) * gridSize);

            std::vector<Triangle> cellTriangles = getTrianglesInArea(cellMin, cellMax);
            // std::cout << "number of triangles in this grid: " << cellTriangles.size() << std::endl;
            
            for (int localZ = 0; localZ < heightmapWidth - cellMin.y; ++localZ) { // gridSize = 8 rez = 5
                for (int localX = 0; localX < heightmapDepth - cellMin.x; ++localX) {

                    int worldX = cellMin.x + float(localX) / float(HEIGHTMAP_RESOLUTION_CAMERA);
                    int worldZ = cellMin.y + float(localZ) / float(HEIGHTMAP_RESOLUTION_CAMERA);
                    int globalX = cellMin.x * HEIGHTMAP_RESOLUTION_CAMERA + localX;
                    int globalZ = cellMin.y * HEIGHTMAP_RESOLUTION_CAMERA + localZ;

                    // std::cout << "globalX: " << globalX << " globalZ: " << globalZ << std::endl;
                    // std::cout << "worldX: " << worldX << " worldZ: " << worldZ << std::endl;
                    // std::cout << "cellMin: " << glm::to_string(cellMin) << " cellMax: " << glm::to_string(cellMax) << std::endl;
                    Ray ray;
                    ray.direction = glm::vec3(0, -1, 0);
                    ray.origin = glm::vec3(worldMin.x + worldX, MAX_HEIGHT, worldMin.y + worldZ);
                    //  std::cout << "ray origin: " << glm::to_string(ray.origin) << std::endl;

                    for (const auto triangle : cellTriangles) {

                        if (ray.origin.x < triangle.min[0] - EPSILON || ray.origin.x > triangle.max[0] + EPSILON ||
                            ray.origin.z < triangle.min[1] - EPSILON || ray.origin.z > triangle.max[1] + EPSILON) {
                        //std::cout << "skipping due to bounds check." << std::endl;
                        //std::cout << "triMin: (" << triangle.min[0] << ", " << triangle.min[1] << "triMax: (" << triangle.max[0] << ", " << triangle.max[1] << std::endl;
                        continue; // Ray origin is outside triangle's bounding box in XZ plane
                        }

                            // std::cout << "Triangle vertices: " << std::endl;
                            // std::cout << "  " << glm::to_string(triangle.vertices[0]) << std::endl;
                            // std::cout << "  " << glm::to_string(triangle.vertices[1]) << std::endl;
                            // std::cout << "  " << glm::to_string(triangle.vertices[2]) << std::endl;
                            // std::cout << "ray origin: " << glm::to_string(ray.origin) << std::endl; 

                        CollisionResult * result = triangle.intersectRay(ray);
                        if (result->collided) {
                            float distance = triangle.getDistanceAlongNormal(ray);
                            if (distance > EPSILON) {
                                cameraHeightMap[globalZ][globalX] = MAX_HEIGHT - distance;
                                // std::cout << "recorded height for  globalX :" << globalX << " globalZ: " << globalZ << " height: " << cameraHeightMap[globalZ][globalX] << std::endl;
                                // Debug output for intersection
                               // debugRayIntersection(ray, triangle, true, distance);
                               break;
                            } else {
                                // std::cout << "collision but distance < EPSILON" << std::endl;
                                // std::cout << "distance: " << distance << std::endl;
                            }
                        } else {
                            // std::cout << "this triangle does not intersect ray - " << std::endl;                               
                        }
                        delete result;
                        result = nullptr;
                    }
                    //assert(cameraHeightMap[globalZ][globalX] > -std::numeric_limits<float>::max());
                }
            }
        }
    }

    // Print a section of the heightmap for debugging
    debugPrintHeightmapSection(0, 0, 64, 64);
}

// Modify the getHeightAt function to include bounds checking and interpolation:

float Terrain::Grid::getHeightAt(float worldX, float worldZ) {
    float localX = (worldX - worldMin.x) * HEIGHTMAP_RESOLUTION_CAMERA;
    float localZ = (worldZ - worldMin.y) * HEIGHTMAP_RESOLUTION_CAMERA;
    
    int x0 = static_cast<int>(std::floor(localX));
    int z0 = static_cast<int>(std::floor(localZ));
    int x1 = x0 + 1;
    int z1 = z0 + 1;
    
    if (x0 < 0 || x1 >= cameraHeightMap[0].size() || z0 < 0 || z1 >= cameraHeightMap.size()) {
        return -std::numeric_limits<float>::max(); // or some default value
    }
    
    float fx = localX - x0;
    float fz = localZ - z0;
    
    float h00 = cameraHeightMap[z0][x0];
    float h10 = cameraHeightMap[z0][x1];
    float h01 = cameraHeightMap[z1][x0];
    float h11 = cameraHeightMap[z1][x1];
    
    // Bilinear interpolation
    float h0 = h00 * (1 - fx) + h10 * fx;
    float h1 = h01 * (1 - fx) + h11 * fx;
    return h0 * (1 - fz) + h1 * fz;
}
