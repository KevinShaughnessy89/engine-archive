#include "TerrainGrid.h"

TerrainGrid::TerrainGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax, 
                    std::vector<glm::vec3> vertices, std::vector<glm::vec3>& indices) :
    gridSize(gridSize),
    worldMin(worldMin),
    worldMax(worldMax) {
        width = worldMax.x - worldMin.x;
        depth = worldMax.y - worldMin.y;
        numCellsX = static_cast<int>(width / gridSize);
        numCellsZ = static_cast<int>(depth / gridSize);
        grid.resize(numCellsX, std::vector<GridCell>(numCellsZ));
        
    HEIGHTMAP_RESOLUTION_CAMERA = 1;
    
    for (int x = 0; x < numCellsX; ++x) {
        for (int z = 0; z < numCellsZ; ++z) {
            grid[x][z].minCoord = worldMin + glm::vec2(x * gridSize, z * gridSize);
            grid[x][z].maxCoord = grid[x][z].minCoord + glm::vec2(gridSize, gridSize);
        }
    }

    generateTriangles(vertices);
}

void TerrainGrid::insertTriangle(TerrainTriangle* triangle) {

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

    // Insert triangle into grid cells
    for (int x = minGridX; x <= maxGridX; ++x) {
        for (int z = minGridZ; z <= maxGridZ; ++z) {
            grid[x][z].triangles.push_back(triangle);
        }
    }    
}

std::vector<TerrainTriangle*> TerrainGrid::getTrianglesInArea(const glm::vec2& worldMin, const glm::vec2& worldMax) {
    std::vector<TerrainTriangle*> result;
    std::unordered_set<TerrainTriangle*> uniqueTriangles;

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

float Terrain::interpolateHeight(const TerrainTriangle* terrainTriangle, const glm::vec3& barycentric) const {
    Triangle* triangle = terrainTriangle->getNarrowBV();
    float height = barycentric.x * triangle->vertices[0].y +
            barycentric.y * triangle->vertices[1].y +
            barycentric.z * triangle->vertices[2].y;
    // std::cout << "interpolated height: " << height << std::endl;
    return height;
}


std::vector<TerrainTriangle*> TerrainGrid::getGridTriangles() {
    std::vector<TerrainTriangle*> result;
    for (const auto& cell : grid) {
        result.insert(result.end(), cell.triangles.begin(), cell.triangles.end());
    }
    return result;
}
