#pragma once;

class TerrainTriangle;

struct GridCell {
    glm::vec2 minCoord;
    glm::vec2 maxCoord;
    std::vector<TerrainTriangles*> triangles;
};

class TerrainGrid {

    public:
        std::vector<std::vector<GridCell>> grid;
        float gridSize;
        glm::vec2 worldMin, worldMax;
        int numCellsX, numCellsZ;

        TerrainGrid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax, std::vector<glm::vec3> vertices);
        void insertTriangle(TerrainTriangle* triangle);
        std::vector<TerrainTriangle*> getTrianglesInArea(const glm::vec2& worldMin, const glm::vec2& worldMax);
        std::vector<TerrainTriangle*> getGridTriangles();
        void generateCollisionHeightMap();
        float getHeightAt(float x, float z);
        void generateTriangles(const std::vector<glm::vec3>& vertices);     
        void generateTerrainUVs();
        std::vector<int> generateGridIndices();   
};