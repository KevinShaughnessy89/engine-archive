#pragma once

#include <random>

#include "EnvironmentState.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/TerrainConfig.hpp"
#include "rendering/InstancedMeshVertex.hpp"

class TerrainAssetFactory {
   public:
    HeightMapGenerator heightMapGenerator = HeightMapGenerator(TerrainConfig::seed);
    std::vector<InstancedMeshVertex> trees;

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
                    // std::cout << "skipped due to slope" << std::endl;

                    continue;
                }

                // instancedModelShader.vert reads only size.x as the instance scale; the other
                // InstancedMeshVertex fields default to zero, which would scale trees to nothing.
                trees.push_back(InstancedMeshVertex{glm::vec3(x, height, z), glm::vec3(1.0f)});
            }
        }

        std::cout << "Final trees size " << trees.size() << std::endl;
    }
};