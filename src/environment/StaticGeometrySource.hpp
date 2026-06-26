#pragma once

#include "core/PrecompiledHeader.hpp"
#include "CollisionShapeGrid.hpp"
#include "rendering/Model.hpp"

class Triangle;
class Model;

class StaticGeometrySource {
        public:
                CollisionShapeGrid collisionGrid;
                std::unique_ptr<Model> model;

                StaticGeometrySource(std::unique_ptr<Model> model, std::vector<CollisionShape*> shapes,
                        int gridSize, int minX, int maxX, int minZ, int maxZ, uint32_t currentSeed,
                        int triangleCount = TerrainConfig::triangleCount);
                ~StaticGeometrySource () = default;

                Model* getModel(){ return model.get(); }

                int gridSize, minX, maxX, minZ, maxZ;
                uint32_t currentSeed;

                std::vector<CollisionShape*> getAllObjects() { return collisionGrid.getAllObjects(); }

                std::vector<CollisionShape*> getObjectsInArea(const glm::vec2& worldMin, const glm::vec2& worldMax) { 
                        return collisionGrid.getObjectsInArea(worldMin, worldMax); 
                }
                std::vector<CollisionShape*> getGridObjects() {}
                std::vector<CollisionShape*> getAdjacentObjects(const glm::vec3& worldPos) {}

};