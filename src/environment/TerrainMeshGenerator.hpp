#pragma once
#include "EnvironmentState.hpp"
#include "TerrainConfig.hpp"
#include "TriangleEntityBuilder.hpp"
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
    uint32_t currentSeed = 0;

    HeightMapGenerator* heightMapGenerator = nullptr;

    TerrainMeshGenerator();

    std::unique_ptr<Model> createModelFromMeshData(TerrainMeshData& meshData);

    TerrainMeshData calculateMeshData(const std::vector<glm::vec3>& vertices, int minX, int minZ,
                                      int maxX, int maxZ, glm::ivec2 gridCoords);

    TerrainMeshData generateMeshData(int gridSize, int minX, int maxX, int minZ, int maxZ,
                                     glm::ivec2 gridCoords);

    void setWorldSize(const glm::vec2& min, const glm::vec2& max) {
        EnvironmentState::worldMin = min;
        EnvironmentState::worldMax = max;
    }

    void generateSeed();

    std::vector<std::vector<glm::vec3>> generateVertices(int minX, int maxX, int minZ, int maxZ);

    std::vector<unsigned int> generateStripIndices();
    std::vector<unsigned int> generateQuadIndices();
    std::vector<glm::vec2> generateNormalizedUVs(const std::vector<glm::vec3>& vertices);

    void generateHeightMap(TerrainMeshData& data, int minX, int minZ, int maxX, int maxZ);

    std::vector<float> generateWorldHeightMap(int resolution, int minX, int minZ, int maxX,
                                              int maxZ);

    std::vector<GLuint> generateHeightMapTextures(const std::vector<float>& heightMapData,
                                                  float minHeight, float maxHeight, int minX,
                                                  int minZ, int maxX, int maxZ, int resolution);

    std::vector<TriangleEntityBuilder> generateTerrainTriangles(
        const std::vector<glm::vec3>& vertices);
};
