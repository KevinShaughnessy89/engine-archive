#pragma once

#include <random>

#include "EnvironmentState.hpp"
#include "TreePlacementData.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/TerrainConfig.hpp"
#include "rendering/InstancedMeshVertex.hpp"

class TerrainAssetFactory {
   public:
    HeightMapGenerator heightMapGenerator = HeightMapGenerator(TerrainConfig::seed);
    std::vector<TreePlacementData> trees;

    void generateTreePlacements() {
        std::mt19937 rng(TerrainConfig::seed);
        std::uniform_real_distribution<float> unit(0.f, 1.f);

        float maxSlope = 0.2f;

        for (int x = EnvironmentState::worldMin.x; x < EnvironmentState::worldMax.x; x += 4) {
            for (int z = EnvironmentState::worldMin.y; z < EnvironmentState::worldMax.y; z += 4) {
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

                TreePlacementData treeData;
                treeData.type = type;  // Example, you can randomize this if needed
                treeData.trees.push_back(
                    InstancedMeshVertex{glm::vec3(x, height, z), glm::vec3(1.0f)});
                trees.push_back(treeData);
            }
        }

        std::cout << "Final trees size " << trees.size() << std::endl;
    }
};