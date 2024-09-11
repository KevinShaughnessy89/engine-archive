#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/Ray.hpp"
#include <glm/gtc/random.hpp>
#include <random>
#include <queue>

class ShaderProgram;
class TerrainTriangle;
class TerrainModelGenerator;
class TerrainTriangleGenerator;
class TerrainGrid;

class Terrain {
    public:
      Terrain(int minX, int maxX, int minZ, int maxZ);
      ~Terrain() = default;
      TerrainGrid* meshGrid;
      TerrainTriangleGenerator* triangleGenerator;
      std::vector<TerrainTriangle*> triangles;
      int minX, maxX, minZ, maxZ;
      int gridSize;
      uint32_t seed;
      float getTerrainHeight(const glm::vec3& worldPosition, const TerrainTriangle* triangle);
      glm::vec3 getBarycentricCoordinates(const glm::vec3& cameraPosition, const TerrainTriangle* triangle) ;
      float interpolateHeight(const TerrainTriangle* triangle, const glm::vec3& barycentric) const;
      std::vector<TerrainTriangle*> getTriangles() { return triangles; }
      void init(uint32_t seed);
      uint32_t hash(uint32_t x);
      void render(ShaderProgram* shader);
  };

#endif