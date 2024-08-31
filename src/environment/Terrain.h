#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include <glm/gtc/random.hpp>
#include <random>
#include <queue>

class ShaderProgram;
class TerrainTriangles;

class Terrain : public CollisionObject {
    public:
        class Grid {
            public:
                struct GridCell {
                    glm::vec2 minCoord;
                    glm::vec2 maxCoord;
                    std::vector<TerrainTriangles*> triangles;
                };
                
                std::vector<std::vector<GridCell>> grid;
                std::vector<std::vector<float>> cameraHeightMap;
                float gridSize;
                int HEIGHTMAP_RESOLUTION_CAMERA;;
                glm::vec2 worldMin, worldMax;
                int numCellsX, numCellsZ;

                Grid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax, std::vector<glm::vec3> vertices);
                void insertTriangle(TerrainTriangle* triangle);
                std::vector<TerrainTriangle*> getTrianglesInArea(const glm::vec2& worldMin, const glm::vec2& worldMax);
                void generateCollisionHeightMap();
                float getHeightAt(float x, float z);
                void generateTriangles(const std::vector<glm::vec3>& vertices);                
        };
        
        Terrain(int minX, int maxX, int minZ, int maxZ, float scale);
        ~Terrain() = default;
        Grid* meshGrid;
        std::vector<glm::vec3> vertices;
        std::vector<unsigned short> indices;
        std::vector<std::vector<float>> heightMap;
        void generateHeightMap();
        void generateMesh();
        float smoothstep(float t);
        void laplacianSmooth(int iterations, float lambda);
        float getTerrainHeight(const glm::vec3& worldPosition, const Triangle* triangle);
        glm::vec3 getBarycentricCoordinates(const glm::vec3& cameraPosition, const Triangle* triangle) ;
        float interpolateHeight(const Triangle* triangle, const glm::vec3& barycentric) const;
        float lerp(float a, float b, float t);
        float perlin2D(float x, float z);
        float octavePerlin2D(float x, float z, int octaves, float persistence, float lacunarity);
        float snapToGrid(float value);
        void init(const char* texturePath);
        float fade(float t);
        float heightMapAt(float x, float z);
        float getScale();
        void loadTexture(const char* texturePath);
        void render(ShaderProgram* shader);
        int HEIGHTMAP_RESOLUTION = 1024;
        static const int NUM_GRADIENTS = 12;
        int triangleCount = 11;
        float tileCount = 10;
        GLuint VAO, VBO, EBO;
        unsigned int textureID;
        const char* texturePath;
        int minX;
        int maxX;
        int minZ;
        int maxZ;
        int width;
        int depth;
        float scale;
        float minHeight;
        float maxHeight;
        int resolution = 1;
        static uint32_t seed;
        static const int PERM_SIZE = 256;
        static uint8_t perm[PERM_SIZE];        
        static void initPermutationTable();
        float grad(int hash, float x, float z) const;
        static void setSeed(uint32_t newSeed);
        static int chunkSize;
        static void setChunkSize(int newChunkSize) { chunkSize = newChunkSize; }
};

#endif