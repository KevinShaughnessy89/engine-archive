#pragma once

#include <random>

#include "EnvironmentState.hpp"
#include "TreePlacementData.hpp"
#include "collision/shapes/Capsule.hpp"
#include "collision/shapes/ColliderFactory.hpp"
#include "common/PairHash.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/Core.hpp"
#include "environment/CollisionShapeGrid.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/TerrainConfig.hpp"
#include "rendering/InstancedMeshVertex.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/ModelLoader.hpp"

class TerrainAssetFactory {
   public:
    HeightMapGenerator heightMapGenerator = HeightMapGenerator(TerrainConfig::seed);

    void generateTreePlacements(std::unordered_map<glm::ivec2, std::unique_ptr<CollisionShapeGrid>,
                                                   PairHash_1>& chunkCollisionGrid) {
        std::mt19937 rng(TerrainConfig::seed);
        std::uniform_real_distribution<float> unit(0.f, 1.f);

        float maxSlope = 0.2f;

        // Bark mesh bounding box includes branches, not just the trunk, so it's useless for
        // sizing a collision capsule - hand-tuned to roughly match trunk thickness instead.
        float pineTrunkRadius = 0.5f;
        float birchTrunkRadius = 0.5f;

        InstancedModel* pineModel = ModelRegistry.getInstancedModel("trees", 0);
        InstancedModel* birchModel = ModelRegistry.getInstancedModel("trees", 1);

        int treeCount = 0;

        for (int x = EnvironmentState::worldMin.x; x < EnvironmentState::worldMax.x; x += 10) {
            for (int z = EnvironmentState::worldMin.y; z < EnvironmentState::worldMax.y; z += 10) {
                float noise = heightMapGenerator.perlinNoise.perlin2D(x * 0.05f, z * 0.05f);
                if (noise < unit(rng)) {
                    continue;
                }

                glm::vec3 normal = heightMapGenerator.getNormalAt(x, z);
                float height = heightMapGenerator.getHeightAt(x, z);

                if (glm::dot(normal, glm::vec3(0.f, 1.f, 0.f)) < maxSlope) {
                    continue;
                }

                TreeType type = (unit(rng) < 0.7f) ? TreeType::Pine : TreeType::Birch;
                InstancedModel* model = (type == TreeType::Pine) ? pineModel : birchModel;
                if (!model) continue;

                auto e = Registry.create();
                ShapeData& shapeData = Registry.emplace<ShapeData>(e);
                auto& capsuleData = ColliderFactory::addCapsule(Registry, e);
                Capsule::defineBoundingVolume(
                    capsuleData, type == TreeType::Pine
                                     ? pineModel->calculateGeometricDataForMaterial("bark")
                                     : birchModel->calculateGeometricDataForMaterial("bark"));
                capsuleData.radius = type == TreeType::Pine ? pineTrunkRadius : birchTrunkRadius;
                capsuleData.currentCenter += glm::vec3(x, height, z);
                shapeData.isStatic = true;

                glm::ivec2 gridCoords = glm::ivec2(
                    static_cast<int>(std::floor(static_cast<float>(x) / TerrainConfig::gridSize)),
                    static_cast<int>(std::floor(static_cast<float>(z) / TerrainConfig::gridSize)));

                if (chunkCollisionGrid.find(gridCoords) == chunkCollisionGrid.end()) {
                    chunkCollisionGrid[gridCoords] = std::make_unique<CollisionShapeGrid>(
                        glm::vec2(gridCoords.x * TerrainConfig::gridSize,
                                  gridCoords.y * TerrainConfig::gridSize),
                        glm::vec2((gridCoords.x + 1) * TerrainConfig::gridSize,
                                  (gridCoords.y + 1) * TerrainConfig::gridSize),
                        std::vector<uint32_t>());
                }

                chunkCollisionGrid[gridCoords]->insertObject(e);

                model->allInstances.push_back(
                    InstancedMeshVertex{glm::vec3(x, height, z), glm::vec3(1.0f)});
                treeCount++;
            }
        }

        std::cout << "Final trees size " << treeCount << std::endl;
    }
};