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
class TerrainMeshGenerator;
class TerrainGenerator;
class TerrainGrid;
class Mesh;
class Model;

class Terrain {
    public:
   
      TerrainGenerator* terrainGenerator;
      TerrainGrid* triangleGrid;

      Terrain(int minX, int maxX, int minZ, int maxZ, uint32_t seed);
      ~Terrain() = default;
      
      std::vector<TerrainTriangle*>& triangles;
      Model* terrainModel;
      
      int minX, maxX, minZ, maxZ;
      int gridSize;
      
      float getTerrainHeight(const glm::vec3& worldPosition, const TerrainTriangle* triangle);
      float interpolateHeight(const TerrainTriangle* triangle, const glm::vec3& barycentric) const;
      std::vector<TerrainTriangle*>& getTriangles() { return triangles; }
      void init(uint32_t seed);
      glm::mat4 getModelMatrix();
      Model* getModel();
  };

#endif