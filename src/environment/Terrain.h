#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"
#include <glm/gtc/random.hpp>
#include <random>

class ShaderProgram;

class Terrain {
    public:
        int HEIGHTMAP_RESOLUTION = 1024;
        static const int PERM_SIZE = 256;
        std::array<int, PERM_SIZE * 2> perm;
        static const int NUM_GRADIENTS = 12;
        void initPermutationTable();
        glm::vec3 calculateVertexPosition(int x, int z, float width, float height, float stepSize);
        float grad(int hash, float x, float y, float z) const;
        std::vector<glm::vec3> vertices;
        std::vector<Triangle> triangles;
        std::vector<unsigned int> indices;
        std::vector<std::vector<float>> heightMap;
        GLuint VAO, VBO, EBO;
        unsigned int textureID;
        const char* texturePath;
        float height;
        float width;
        float scale;
        float minHeight;
        float maxHeight;
        int resolution = 4;
        Terrain(float width, float height, float scale);
            ~Terrain() = default;
        void generateHeightMap();
        void generateMesh();
        float smoothstep(float t);
        void laplacianSmooth(int iterations, float lambda);
        float lerp(float a, float b, float t);
        float perlin2D(float x, float z);
        float bicubicInterpolateHelper(float p[4][4], float x, float y) const;
        float bicubicNoise(float x, float z) const;
        float octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity);
        float getHeightAtWorld(float worldX, float worldZ);
        void init(const char* texturePath);
        float heightMapAt(float x, float z);
        float getWorldHeight(float worldX, float worldZ);
        // float findCameraHeight(float worldX, float worldZ);
        float getMapHeight();
        float getMapWidth();
        float getScale();
        void calculateNormals();
        void loadTexture(const char* texturePath);
        void render(ShaderProgram* shader);

        class Grid {

            struct GridCell {
                glm::vec2 minCoord;
                glm::vec2 maxCoord;
                std::vector<Triangle> triangles;
            };
            
            std::vector<std::vector<GridCell>> grid;
            float cellSize;
            glm::vec2 worldMin, worldMax;
            int gridWidth, gridDepth;

            Grid(float cellSize, glm::vec2 worldMin, glm::vec2 worldMax, int gridWidth, int gridDepth) :
                cellSize(cellSize),
                worldMin(worldMin),
                worldMax(worldMax),
                gridWidth(gridWidth),
                gridDepth(gridDepth) {
                    gridWidth = static_cast<int>((worldMax.x - worldMin.x) / cellSize) + 1;
                    gridDepth = static_cast<int>((worldMax.y - worldMin.y) / cellSize) + 1;
                    grid.resize(gridWidth, std::vector<GridCell>(gridDepth));

                for (int x = 0; x < gridWidth; ++x) {
                    for (int y = 0; y < gridDepth; ++y) {
                        grid[x][y].minCoord = worldMin + glm::vec2(x * cellSize, y * cellSize);
                        grid[x][y].maxCoord = grid[x][y].minCoord + glm::vec2(cellSize, cellSize);
                    }
                }
            }

            void insertTriangle(const Triangle& triangle) {
                float max = -std::numeric_limits<float>::max();
                float min = std::numeric_limits<float>::max();
                int maxVertex = -1;
                int minVertex = -1;

                for (int i = 0; i < 3; i++) {
                    float lengthSqr = glm::length2(triangle.vertices[i]);
                    if (lengthSqr < min) {
                        min = lengthSqr;
                        minVertex = i;
                    }
                    if (lengthSqr > max) {
                        max = lengthSqr;
                        maxVertex = i;
                    }
                }

                glm::vec3 triMin = triangle.vertices[minVertex];
                glm::vec3 triMax = triangle.vertices[maxVertex];

                int minX = static_cast<int>((triMin.x - worldMin.x) / cellSize);
                int minY = static_cast<int>((triMin.y - worldMin.y) / cellSize);
                int maxX = static_cast<int>((triMax.x - worldMin.x) / cellSize);
                int maxY = static_cast<int>((triMax.y - worldMin.y) / cellSize);

                for (int x = minX; x <= maxX; ++x) {
                    for (int y = minY; y <= maxY; ++y) {
                        if (x >= 0 && x < gridWidth && y >= 0 && y < gridDepth) { // bounds check in case of rogue vertex points
                            grid[x][y].triangles.push_back(triangle);
                        }
                    }
                }
            }

            std::vector<Triangle> getTrianglesInArea(glm::vec2 min, glm::vec2 max) {
                std::vector<Triangle> result;
                int minX = static_cast<int>((min.x - worldMin.x) / cellSize);
                int minY = static_cast<int>((min.y - worldMin.y) / cellSize);
                int maxX = static_cast<int>((max.x - worldMin.x) / cellSize);
                int maxY = static_cast<int>((max.y - worldMin.y) / cellSize);

                for (int x = minX; x <= maxX; ++x) {
                    for (int y = minY; y <= maxY; ++y) {
                        if (x >= 0 && x < gridWidth && y >= 0 && y < gridDepth) {
                            result.insert(result.end(), grid[x][y].triangles.begin(), grid[x][y].triangles.end());
                        }
                    }
                }
                return result;
            }
        };

};

#endif