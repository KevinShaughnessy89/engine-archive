#ifndef _GROUNDPLANE
#define _GROUNDPLANE
#include "core/PrecompiledHeader.hpp"
#include "collision/shapes/Triangle.hpp"
#include "collision/shapes/Ray.hpp"
#include <glm/gtc/random.hpp>
#include "rendering/ModelUpdateable.hpp"
#include <random>
#include <queue>

class ShaderProgram;
class TerrainTriangle;
class TerrainMeshGenerator;
class TerrainGrid;
class Mesh;
class Model;
enum class BiomeType : int;
class HeightMapGenerator;

class Terrain : public ModelUpdateable {
    public:
   
      TerrainGrid* triangleGrid;
      std::vector<TerrainTriangle*>& triangles;

      Terrain(Model* terrainModel, std::vector<TerrainTriangle*> triangles, TerrainGrid* triangleGrid, int gridSize, int minX, int maxX, int minZ, int maxZ, int triangleCount = 100);
      ~Terrain() = default;
      int gridSize, minX, maxX, minZ, maxZ;

      void createModel() override {}
      std::vector<UniformData>& update() override { 
        return latestUniforms;
      }

      std::vector<TerrainTriangle*> getTerrainTriangles() { return triangles; }
      
      std::pair<const TerrainTriangle*, float> getTerrainHeight(const glm::vec3& worldPosition, const TerrainTriangle* triangle);
      float interpolateHeight(const TerrainTriangle* triangle, const glm::vec3& barycentric) const;
      glm::mat4 getModelMatrix();
      Model* getModel();
  };

#endif