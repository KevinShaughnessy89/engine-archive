#include "Terrain.h"
#include "/home/kevinshaughnessy89/engine/src/rendering/ShaderProgram.h"
#include "/home/kevinshaughnessy89/engine/src/collision/ContactResolver.h"
#include "/home/kevinshaughnessy89/engine/src/environment/TerrainTriangles.h"

Terrain::Terrain(int minX, int maxX, int minZ, int maxZ, float scale) : minX(minX), maxX(maxX), minZ(minZ), maxZ(maxZ),
                    scale(scale) {
    width = maxX - minX;
    depth = maxZ - minZ;
    float maxHeight = -std::numeric_limits<float>::max();
    float minHeight = std::numeric_limits<float>::max();
}

const float gridSpacing = 32.0f;  // Should match the value in perlin2D

float Terrain::snapToGrid(float value) {
    return std::round(value / resolution) * resolution;
}


float Terrain::getScale() {
    return scale;
}

void Terrain::init(const char* texturePath) {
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

float Terrain::getTerrainHeight(const glm::vec3& worldPosition, const TerrainTriangle* startTriangle) {
    std::queue<const TerrainTriangle*> triangleQueue;
    std::unordered_set<const TerrainTriangle*> visitedTriangles;
    
    triangleQueue.push(startTriangle);
    visitedTriangles.insert(startTriangle);

    while (!triangleQueue.empty()) {
        const TerrainTriangle* currentTriangle = triangleQueue.front();
        triangleQueue.pop();

        glm::vec3 barycentric = getBarycentricCoordinates(worldPosition, currentTriangle);
        
        if (currentTriangle->getNarrowBV()->isPointInTriangleBarycentric(barycentric)) {
            return interpolateHeight(currentTriangle, barycentric);
        }


        for (int i = 0; i < 3; ++i) {
            const TerrainTriangle* adjacent = currentTriangle->adjacentTriangles[i];
            if (adjacent && visitedTriangles.find(adjacent) == visitedTriangles.end()) {
                triangleQueue.push(adjacent);
                visitedTriangles.insert(adjacent);
            }
        }
    }

    // No valid intersection found
    return std::numeric_limits<float>::lowest();
}

float Terrain::interpolateHeight(const TerrainTriangle* terrainTriangle, const glm::vec3& barycentric) const {
    Triangle* triangle = terrainTriangle->getNarrowBV();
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