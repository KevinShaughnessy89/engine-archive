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
enum class BiomeType : int;
class HeightMapGenerator;

class Terrain {
    public:
   
      TerrainGrid* triangleGrid;
      Model* terrainModel;
      std::vector<TerrainTriangle*>& triangles;


      Terrain(Model* terrainModel, std::vector<TerrainTriangle*> triangles, int gridSize, int minX, int maxX, int minZ, int maxZ, int triangleCount = 100);
      ~Terrain() = default;

      std::vector<TerrainTriangle*> getTerrainTriangles() { return triangles; }
      
      float getTerrainHeight(const glm::vec3& worldPosition, const TerrainTriangle* triangle);
      float interpolateHeight(const TerrainTriangle* triangle, const glm::vec3& barycentric) const;
      glm::mat4 getModelMatrix();
      Model* getModel();
  };

#endif