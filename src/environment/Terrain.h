#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "/home/kevinshaughnessy89/engine/src/rendering/IOpenGL.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Triangle.h"
#include "/home/kevinshaughnessy89/engine/src/collision/Ray.h"
#include <glm/gtc/random.hpp>
#include <random>
#include <queue>

class ShaderProgram;

class Terrain {
    public:
        class Grid {
            public:
                struct GridCell {
                    glm::vec2 minCoord;
                    glm::vec2 maxCoord;
                    std::vector<Triangle*> triangles;
                };
                
                std::vector<std::vector<GridCell>> grid;
                std::vector<std::vector<float>> cameraHeightMap;
                float gridSize;
                int HEIGHTMAP_RESOLUTION_CAMERA;;
                glm::vec2 worldMin, worldMax;
                int numCellsX, numCellsZ;

                Grid(float gridSize, glm::vec2 worldMin, glm::vec2 worldMax, std::vector<glm::vec3> vertices);
                void insertTriangle(Triangle* triangle);
                std::vector<Triangle*> getTrianglesInArea(const glm::vec2& worldMin, const glm::vec2& worldMax);
                void generateCollisionHeightMap();
                float getHeightAt(float x, float z);
                void generateTriangles(const std::vector<glm::vec3>& vertices);                
                void calculateTriangleMinMax(Triangle* triangle);
                void debugPrintHeightmapSection(int startX, int startZ, int width, int height);
                void debugRayIntersection(const Ray& ray, const Triangle& triangle, bool intersects, float distance);
        };

        int HEIGHTMAP_RESOLUTION = 1024;
        static const int PERM_SIZE = 256;
        std::array<int, PERM_SIZE * 2> perm;
        static const int NUM_GRADIENTS = 12;
        int triangleCount = 150;
        float tileCount = 10;
        void initPermutationTable();
        glm::vec3 calculateVertexPosition(int x, int z, float width, float height, float stepSize);
        float grad(int hash, float x, float y, float z) const;
        Grid* meshGrid;
        std::vector<glm::vec3> vertices;
        std::vector<unsigned short> indices;
        std::vector<std::vector<float>> heightMap;
        GLuint VAO, VBO, EBO;
        unsigned int textureID;
        const char* texturePath;
        float height;
        float width;
        float scale;
        float minHeight;
        float maxHeight;
        int resolution = 1;
        Terrain(float width, float height, float scale);
            ~Terrain() = default;
        void generateHeightMap();
        void generateMesh();
        float smoothstep(float t);
        void laplacianSmooth(int iterations, float lambda);
        float getTerrainHeight(const glm::vec3& worldPosition, const Triangle* triangle);
        glm::vec3 getBarycentricCoordinates(const glm::vec3& cameraPosition, const Triangle* triangle) ;
        float interpolateHeight(const Triangle& triangle, const glm::vec3& barycentric) const;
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
};

#endif