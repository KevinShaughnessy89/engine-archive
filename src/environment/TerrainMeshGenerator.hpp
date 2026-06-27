#pragma once
#include "TerrainConfig.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/TerrainMeshGeneratorStructs.hpp"
#include "rendering/Model.hpp"

class TerrainTriangle;
class Texture;
class Model;
class Terrain;
class HeightMapGenerator;

class TerrainMeshGenerator {
   public:
    int triangleCount = TerrainConfig::triangleCount;
    bool useTriangleStrips = TerrainConfig::useTriangleStrips;
    uint32_t currentSeed = 0;
    glm::vec2 worldMin = glm::vec2(0.0f, 0.0f);
    glm::vec2 worldMax = glm::vec2(1.0f, 1.0f);
    float globalMinHeight = std::numeric_limits<float>::max();
    float globalMaxHeight = std::numeric_limits<float>::lowest();

    HeightMapGenerator* heightMapGenerator = nullptr;

    TerrainMeshGenerator(int triangleCount, bool useTriangleStrips);

    std::unique_ptr<Model> createModelFromMeshData(TerrainMeshData& meshData);

    TerrainMeshData calculateMeshData(const std::vector<entt::entity>& terrainTriangles,
                                      const std::vector<glm::vec3>& vertices, int minX, int minZ,
                                      int maxX, int maxZ);

    TerrainMeshData generateMeshData(int gridSize, int minX, int maxX, int minZ, int maxZ);

    void setWorldSize(const glm::vec2& min, const glm::vec2& max) {
        worldMin = min;
        worldMax = max;
    }

    void generateSeed();

    std::vector<glm::vec3> generateVertices(int minX, int maxX, int minZ, int maxZ);

    std::vector<unsigned int> generateStripIndices();
    std::vector<unsigned int> generateQuadIndices();
    std::vector<glm::vec3> calculateSmoothNormals(
        const std::vector<entt::entity>& terrainTriangles);
    std::vector<glm::vec2> generateNormalizedUVs(const std::vector<glm::vec3>& vertices);

    std::vector<glm::vec3> calculateTangents(const std::vector<unsigned int>& indices,
                                             const std::vector<glm::vec3>& vertices,
                                             const std::vector<glm::vec2>& uvs);

    std::vector<glm::vec3> calculateBitangents(std::vector<glm::vec3>& tangents,
                                               const std::vector<glm::vec3>& vertices,
                                               const std::vector<unsigned int>& indices,
                                               const std::vector<glm::vec2>& uvs,
                                               std::vector<glm::vec3> normals);

    void OrthogonalizeAndNormalizeTBN(const std::vector<glm::vec3>& normals,
                                      std::vector<glm::vec3>& tangents,
                                      std::vector<glm::vec3>& bitangents);

    void generateHeightMap(TerrainMeshData& data, int minX, int minZ, int maxX, int maxZ);

    std::vector<GLuint> generateHeightMapTexture(const std::vector<float>& heightMapData,
                                                 float minHeight, float maxHeight, int minX,
                                                 int minZ, int maxX, int maxZ);

    std::vector<entt::entity> generateTerrainTriangles(std::vector<glm::vec3>& vertices);

    bool triangleContainsVertex(entt::entity searchTriangle, unsigned int index);
};
