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
class TerrainModelGenerator;
class TerrainTriangleGenerator;

class TerrainManager {
    public:
        
        TerrainGrid* terrainGrid;
        TerrainTriangleGenerator* triangleGenerator;
        TerrainModelGenerator modelGenerator;
        ~Terrain() = default;
        Grid* meshGrid;
        std::vector<glm::vec3> vertices;
        std::vector<unsigned short> indices;
        std::vector<std::vector<float>> heightMap;
        
        float getTerrainHeight(const glm::vec3& worldPosition, const Triangle* triangle);
        glm::vec3 getBarycentricCoordinates(const glm::vec3& cameraPosition, const Triangle* triangle) ;
        float interpolateHeight(const Triangle* triangle, const glm::vec3& barycentric) const;
        float snapToGrid(float value);
        void init(const char* texturePath);

        float getScale();
        void loadTexture(const char* texturePath);
        void render(ShaderProgram* shader);
 
        GLuint VAO, VBO, EBO;
        unsigned int textureID;
        const char* texturePath;
  
        float grad(int hash, float x, float z) const;
        static void setSeed(uint32_t newSeed);
        static int chunkSize;
        static void setChunkSize(int newChunkSize) { chunkSize = newChunkSize; }
};

#endif