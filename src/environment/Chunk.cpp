#include "Chunk.hpp"

#include "Terrain.hpp"
#include "TerrainGrid.hpp"
#include "TerrainMeshGenerator.hpp"
#include "TerrainTriangle.hpp"

bool Chunk::generateTerrain(TerrainMeshGenerator* meshGenerator) {
    Model* terrainModel = meshGenerator->createModelFromMeshData(meshData);
    this->terrain = new Terrain(terrainModel, meshData.triangles, terrainGrid, size, minX, maxX,
                                minZ, maxZ, triangleCount);

    if (terrainModel && terrain) {
        attributeGenerationCompleted = true;
        return true;
    }
    return false;
}

std::vector<TerrainTriangle*> Chunk::getTerrainTriangles() {
    return terrain->getTerrainTriangles();
}
