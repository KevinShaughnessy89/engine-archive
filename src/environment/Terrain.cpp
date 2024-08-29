#include "Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"

uint8_t Terrain::perm[Terrain::PERM_SIZE];
uint32_t Terrain::seed = 0;

Terrain::Terrain(int minX, int maxX, int minZ, int maxZ, float scale) : minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ),
                    scale(scale) {
    width = maxX - minX;
    depth = maxZ - minZ;
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
}

const float gridSpacing = 32.0f;  // Should match the value in perlin2D


void Terrain::initPermutationTable() {
    std::mt19937 gen(seed);
    std::uniform_int_distribution<> dis(0, PERM_SIZE - 1);
    for (int i = 0; i < PERM_SIZE; i++) {
        perm[i] = static_cast<uint8_t>(dis(gen));
    }
}


float Terrain::octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity) {

    float total = 0.0f;
    float frequency = 0.1f; // good for a small range around 1
    float amplitude = 10.0f;
    float maxValue = 0.0f;

    for (int i = 0; i < octaves; i++) {
        total += (perlin2D(x * frequency, z * frequency) * 0.5 + 0.5f) * amplitude * scale;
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
    heightMap.resize(width, std::vector<float>(depth, 0.0f));

    for (int z = 0; z < depth; ++z) {
        for (int x = 0; x < width; ++x) {
            // Keep x and z as is, just divide by resolution to maintain the same overall scale
            float scaledX = static_cast<float>(x) / resolution * noiseScale;
            float scaledZ = static_cast<float>(z) / resolution * noiseScale;

            float noiseValue = octavePerlin2D(scaledX, scaledZ, octaves, persistence, lacunarity) * scale;

            // float scaledNoiseValue = noiseValue * scale;
            // std::cout << "  Scaled noise value: " << scaledNoiseValue << std::endl;

            heightMap[x][z] = noiseValue;
                // std::cout << "Generating height for point (" << x << ", " << z << "):" << std::endl;
                // std::cout << "  scaledX: " << scaledX << ", scaledZ: " << scaledZ << std::endl;
                // std::cout << "  octaves: " << octaves << ", persistence: " << persistence << ", lacunarity: " << lacunarity << std::endl;
                // std::cout << "  scale: " << scale << std::endl;
                // std::cout << "  Raw noise value: " << noiseValue << std::endl;
                // std::cout << "  Final height value: " << heightMap[x][z] << std::endl;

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
}

float Terrain::snapToGrid(float value) {
    return std::round(value / GRID_RESOLUTION) * GRID_RESOLUTION;
}

void Terrain::generateMesh() {

    // Generate vertices
    for (int z = 0; z < triangleCount; z++) {
        for (int x = 0; x < triangleCount; x++) {
            float t_x = static_cast<float>(x) / (triangleCount - 1);
            float t_z = static_cast<float>(z) / (triangleCount - 1);
            float posX = minX + t_x * (maxX - minX);
            float posZ = minZ + t_z * (maxZ - minZ);
            float posY = heightMapAt(posX, posZ);
            glm::vec3 vertex = glm::vec3(posX, posY, posZ);
            vertices.push_back(vertex);
        }
    }

    this->meshGrid = new Grid(1, glm::vec2(0.0f, 0.0f), glm::vec2( static_cast<float>(width), static_cast<float>(depth)), vertices);
    
    for (int z = 0; z < triangleCount - 1; z++) {
        if (z > 0) {
            indices.push_back(z * triangleCount); // 150 - 300
        }
        for (int x = 0; x < triangleCount; x++) {
            indices.push_back((z * triangleCount + x));
            indices.push_back(((z + 1) * triangleCount + x)); 
        }
        
        if (z < triangleCount - 2) { // start and end of each row have their own degen triangle
            indices.push_back((z + 1) * triangleCount + (triangleCount - 1)); // 449

        }
    }
}
 
float Terrain::heightMapAt(float x, float z) { // input is world coordinates
    // Normalize the world coordinates to [0, 1]
    float normalizedX = (x - minX) / (maxX - minX);
    float normalizedZ = (z - minZ) / (maxZ - minZ);
    
    // Convert normalized coordinates to height map indices
    int heightMapX = static_cast<int>(normalizedX * (heightMap.size() - 1));
    int heightMapZ = static_cast<int>(normalizedZ * (heightMap[0].size() - 1));
    
    heightMapX = std::clamp(heightMapX, 0, static_cast<int>(heightMap.size() - 1));
    heightMapZ = std::clamp(heightMapZ, 0, static_cast<int>(heightMap[0].size() - 1));
    
    return heightMap[heightMapZ][heightMapX];
}

float Terrain::smoothstep(float t) {
    return t * t * (3 - 2 * t);
} 

float Terrain::lerp(float a, float b, float t) {
    return a + t * (b - a);
}

float Terrain::fade(float t) {
    return t * t * t * (t * (t * 6 - 15) + 10);
}

// optimized approach to producing gradients. Uses bitwise operations to create
// psuedo random gradients without direction vectors.
float Terrain::grad(int hash, float x, float z) const {
    int h = hash & 3;
    float u = h < 2 ? x : z;
    float v = h < 2 ? z : x;
    return ((h & 1) ? -u : u) + ((h & 2) ? -2.0f * v : 2.0f * v);
}

void Terrain::setSeed(uint32_t newSeed) {
    seed = newSeed;
}

float Terrain::perlin2D(float x, float z) {
    int X = static_cast<int>(std::floor(x)) & 255;
    int Z = static_cast<int>(std::floor(z)) & 255;

    x -= std::floor(x);
    z -= std::floor(z);

    float u = fade(x);
    float w = fade(z);

    int A  = perm[X] + Z;
    int AA = perm[A];
    int AB = perm[A + 1];
    int B  = perm[X + 1] + Z;
    int BA = perm[B];
    int BB = perm[B + 1];

    return lerp(w, lerp(u, grad(perm[AA], x, z),
                            grad(perm[BA], x-1, z)),
                    lerp(u, grad(perm[AB], x, z-1),
                            grad(perm[BB], x-1, z-1)));
}

float cubicInterpolate(float p0, float p1, float p2, float p3, float t) {
    float a0 = p3 - p2 - p0 + p1;
    float a1 = p0 - p1 - a0;
    float a2 = p2 - p0;
    float a3 = p1;
    return a0 * t * t * t + a1 * t * t + a2 * t + a3;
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
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned short), indices.data(), GL_STATIC_DRAW);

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
    glDrawElements(GL_TRIANGLE_STRIP, indices.size(), GL_UNSIGNED_SHORT, 0);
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
        numCellsX = static_cast<int>((worldMax.x - worldMin.x) / gridSize);
        numCellsZ = static_cast<int>((worldMax.y - worldMin.y) / gridSize);
        grid.resize(numCellsX, std::vector<GridCell>(numCellsZ));
        
    HEIGHTMAP_RESOLUTION_CAMERA = 1;
    
    for (int x = 0; x < numCellsX; ++x) {
        for (int z = 0; z < numCellsZ; ++z) {
            grid[x][z].minCoord = worldMin + glm::vec2(x * gridSize, z * gridSize);
            grid[x][z].maxCoord = grid[x][z].minCoord + glm::vec2(gridSize, gridSize);
        }
    }

    generateTriangles(vertices);

    // for (int x = 0; x < numCellsX; x++) {
    //     for (int z = 0; z < numCellsZ; z++) {
    //         int i = 0;
    //         std::cout << "for grid (" << x << ", " << z << ") triangles:" << grid[x][z].triangles.size() << std::endl;
    //         std::cout << "minCoord: " << grid[x][z].minCoord.x << " " << grid[x][z].minCoord.y << " maxCoord: " << grid[x][z].maxCoord.x <<  " " << grid[x][z].maxCoord.y << std::endl;
    //         for (const auto& triangle : grid[x][z].triangles) {
    //             i++;
    //             std::cout << "triangle " << i << std::endl;
    //             std::cout << "vertex 1:" <<  glm::to_string(triangle->vertices[0]) << std::endl;
    //             std::cout << "vertex 2:" <<  glm::to_string(triangle->vertices[1]) << std::endl;
    //             std::cout << "vertex 3:" <<  glm::to_string(triangle->vertices[2]) << std::endl;
    //         }
    //     }
    // }
}

void Terrain::Grid::generateTriangles(const std::vector<glm::vec3>& vertices) {
    int trianglesPerGrid = 150;
    std::vector<std::vector<Triangle*>> triangleGrid((trianglesPerGrid - 1) * 2, std::vector<Triangle*>(trianglesPerGrid - 1));
    int i = 0;

    for (int z = 0; z < trianglesPerGrid - 1; z++) {
        for (int x = 0; x < trianglesPerGrid - 1; x++) {
            // First triangle of the quad
            Triangle* triangle1 = new Triangle(
                 vertices[z * trianglesPerGrid + x],
                 vertices[z * trianglesPerGrid + (x + 1)],
                 vertices[(z + 1) * trianglesPerGrid + x]
            );
            insertTriangle(triangle1);
            triangleGrid[z * 2][x] = triangle1;
            // Second triangle of the quad
            Triangle* triangle2 = new Triangle(
                 vertices[z * trianglesPerGrid + (x + 1)],
                 vertices[(z + 1) * trianglesPerGrid + (x + 1)],
                 vertices[(z + 1) * trianglesPerGrid + x]
            );
            insertTriangle(triangle2);
            triangleGrid[z * 2 + 1][x] = triangle2;
        }
    }

    // Second pass: Establish connections
    for (int z = 0; z < (trianglesPerGrid - 1) * 2; z++) {
        for (int x = 0; x < trianglesPerGrid - 1; x++) {
            
            Triangle* currentTriangle = triangleGrid[z][x];
            // std::cout << "current triangle: " << currentTriangle->index << std::endl;
            // Connect to the triangle sharing the hypotenuse (always exists)
            currentTriangle->adjacentTriangles[0] = triangleGrid[z ^ 1][x];
            if (currentTriangle->adjacentTriangles[0]) {
                // std::cout << "triangle sharing hypotenuse: " << currentTriangle->adjacentTriangles[0]->index << std::endl;
            }
            // Connect to the triangle on the right (if it exists)
            if (x < trianglesPerGrid - 2) {
                currentTriangle->adjacentTriangles[1] = triangleGrid[z][x + 1];
                // std::cout << "triangle sharing right side: " << currentTriangle->adjacentTriangles[1]->index << std::endl;
            }

            int zAdjacent = (z % 2 == 0) ? z + 2 : z - 2;
            // std::cout << "zAdjacent for z = " << z << " x = " << x << " - " << zAdjacent << std::endl;
        
            // Connect to the triangle above/below (if it exists)
            if (zAdjacent >= 0 && zAdjacent < (trianglesPerGrid - 1) * 2) {
                currentTriangle->adjacentTriangles[2] = triangleGrid[zAdjacent][x];
                // std::cout << "triangle above/below: " << currentTriangle->adjacentTriangles[2]->index << std::endl;
            }
            else {
                currentTriangle->adjacentTriangles[2] = nullptr;
            }
        }
    }

    // Clean up the temporary grid
    triangleGrid.clear();
}

void Terrain::Grid::insertTriangle(Triangle* triangle) {
            //    std::cout << "triangle " << triangle->index << std::endl;
            //     std::cout << "vertex 1:" <<  glm::to_string(triangle->vertices[0]) << std::endl;
            //     std::cout << "vertex 2:" <<  glm::to_string(triangle->vertices[1]) << std::endl;
            //     std::cout << "vertex 3:" <<  glm::to_string(triangle->vertices[2]) << std::endl;
    // Convert world coordinates to grid indices
    int minGridX = static_cast<int>((triangle->min.x - worldMin.x) / gridSize);
    int minGridZ = static_cast<int>((triangle->min.z - worldMin.y) / gridSize);
    int maxGridX = static_cast<int>((triangle->max.x - worldMin.x) / gridSize);
    int maxGridZ = static_cast<int>((triangle->max.z - worldMin.y) / gridSize);

    // Clamp grid indices to valid range
    minGridX = std::max(0, std::min(minGridX, numCellsX - 1));
    minGridZ = std::max(0, std::min(minGridZ, numCellsZ - 1));
    maxGridX = std::max(0, std::min(maxGridX, numCellsX - 1));
    maxGridZ = std::max(0, std::min(maxGridZ, numCellsZ - 1));
    // std::cout << "minX: " << minGridX << ", minZ: " << minGridZ << ", maxX: " << maxGridX << ", maxZ: " << maxGridZ << std::endl;

    // Insert triangle into grid cells
    for (int x = minGridX; x <= maxGridX; ++x) {
        for (int z = minGridZ; z <= maxGridZ; ++z) {
            // std::cout << "inserted triangle:" << std::endl;
            // std::cout << "vertex 1:" <<  glm::to_string(triangle->vertices[0]) << std::endl;
            // std::cout << "vertex 2:" <<  glm::to_string(triangle->vertices[1]) << std::endl;
            // std::cout << "vertex 3:" <<  glm::to_string(triangle->vertices[2]) << std::endl;

            grid[x][z].triangles.push_back(triangle);
        }
    }    
}

std::vector<Triangle*> Terrain::Grid::getTrianglesInArea(const glm::vec2& worldMin, const glm::vec2& worldMax) {
    std::vector<Triangle*> result;
    std::unordered_set<Triangle*> uniqueTriangles;

    // Convert world coordinates to grid indices and clamp to grid bounds
    int minGridX = std::max(0, std::min(static_cast<int>((worldMin.x - this->worldMin.x) / gridSize), numCellsX - 1));
    int minGridY = std::max(0, std::min(static_cast<int>((worldMin.y - this->worldMin.y) / gridSize), numCellsZ - 1));
    int maxGridX = std::max(0, std::min(static_cast<int>((worldMax.x - this->worldMin.x) / gridSize), numCellsX - 1));
    int maxGridY = std::max(0, std::min(static_cast<int>((worldMax.y - this->worldMin.y) / gridSize), numCellsZ - 1));

    // Collect unique triangles from the grid cells
    for (int x = minGridX; x <= maxGridX; ++x) {
        for (int y = minGridY; y <= maxGridY; ++y) {
            for (auto triangle : grid[x][y].triangles) {
                uniqueTriangles.insert(triangle);
            }
        }
    }

    result.reserve(uniqueTriangles.size());
    for (auto trianglePtr : uniqueTriangles) {
        result.push_back(trianglePtr);
    }

    return result;
}

float Terrain::getTerrainHeight(const glm::vec3& worldPosition, const Triangle* startTriangle) {
    std::queue<const Triangle*> triangleQueue;
    std::unordered_set<const Triangle*> visitedTriangles;
    
    triangleQueue.push(startTriangle);
    visitedTriangles.insert(startTriangle);

    while (!triangleQueue.empty()) {
        const Triangle* currentTriangle = triangleQueue.front();
        triangleQueue.pop();

        glm::vec3 barycentric = getBarycentricCoordinates(worldPosition, currentTriangle);
        
        if (currentTriangle->isPointInTriangleBarycentric(barycentric)) {
            return interpolateHeight(currentTriangle, barycentric);
        }


        for (int i = 0; i < 3; ++i) {
            const Triangle* adjacent = currentTriangle->adjacentTriangles[i];
            if (adjacent && visitedTriangles.find(adjacent) == visitedTriangles.end()) {
                triangleQueue.push(adjacent);
                visitedTriangles.insert(adjacent);
            }
        }
    }

    // No valid intersection found
    return std::numeric_limits<float>::lowest();
}

float Terrain::interpolateHeight(const Triangle* triangle, const glm::vec3& barycentric) const {
    float height = barycentric.x * triangle->vertices[0].y +
            barycentric.y * triangle->vertices[1].y +
            barycentric.z * triangle->vertices[2].y;
    // std::cout << "interpolated height: " << height << std::endl;
    return height;
}

glm::vec3 Terrain::getBarycentricCoordinates(const glm::vec3& cameraPosition, const Triangle* triangle) {

    // Extract x and z coordinates for calculation
    float x = cameraPosition.x;
    float z = cameraPosition.z;
    float x1 = triangle->vertices[1].x;
    float z1 = triangle->vertices[1].z;
    float x2 =  triangle->vertices[2].x; 
    float z2 =  triangle->vertices[2].z;
    float x3 =  triangle->vertices[3].x;
    float z3 =  triangle->vertices[3].z;

    // Calculate barycentric coordinates
    float denominator = ((z2 - z3) * (x1 - x3) + (x3 - x2) * (z1 - z3));
     
    float u = ((z2 - z3) * (x - x3) + (x3 - x2) * (z - z3)) / denominator;
    float v = ((z3 - z1) * (x - x3) + (x1 - x3) * (z - z3)) / denominator;
    float w = 1.0f - u - v;

    glm::vec3 barycentricCoordinates = glm::vec3(u, v, w);

    return barycentricCoordinates;
}