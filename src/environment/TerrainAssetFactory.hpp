#pragma once

#include <random>

#include "EnvironmentState.hpp"
#include "TreePlacementData.hpp"
#include "collision/shapes/Capsule.hpp"
#include "collision/shapes/ColliderFactory.hpp"
#include "common/PairHash.hpp"
#include "components/collision/ShapeData.hpp"
#include "core/Config.hpp"
#include "core/Core.hpp"
#include "environment/CollisionShapeGrid.hpp"
#include "environment/HeightMapGenerator.hpp"
#include "environment/TerrainConfig.hpp"
#include "rendering/AssetFilePath.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/GLState.hpp"
#include "rendering/InstancedMeshVertex.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/ModelLoader.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/TextureState.hpp"
#include "stb_image_write.h"

struct ImposterBaker {
    GLuint captureFBO = 0;
    GLuint depthRBO = 0;
    int tileSize = 128;
    GLuint colorTexture = 0;

    int gridRes = 8;                         // e.g. 8 -> 8x8 = 64 views
    std::vector<unsigned char> atlasPixels;  // gridRes*tileSize square, RGBA

    // Baking runs from EnvironmentManager::init(), before SunState is populated and before
    // Display.init() generates the IBL irradiance map, so the full PBR instancedModelShader
    // (which reads sunColor/ambientStrength/irradianceMap/lightPos) isn't usable here -- those
    // uniforms would all still be at their GL-default zero. This shader just unlit-samples
    // textureDiffuse with the same alpha cutout the real shader uses, so the baked atlas is the
    // plain albedo rather than solid black.
    ShaderProgram* bakeShader = nullptr;

    void init() {
        int atlasSize = gridRes * tileSize;
        atlasPixels.resize(atlasSize * atlasSize * 4, 0);

        bakeShader = new ShaderProgram(Config::instancedModelVertexPath,
                                       Config::imposterBakeFragmentPath);

        glGenFramebuffers(1, &captureFBO);
        glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);

        glGenTextures(1, &colorTexture);
        glBindTexture(GL_TEXTURE_2D, colorTexture);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_SRGB8_ALPHA8, tileSize, tileSize, 0, GL_RGBA,
                     GL_UNSIGNED_BYTE, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, colorTexture,
                               0);

        glGenRenderbuffers(1, &depthRBO);
        glBindRenderbuffer(GL_RENDERBUFFER, depthRBO);
        glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, tileSize, tileSize);
        glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, depthRBO);
        glBindFramebuffer(GL_FRAMEBUFFER, 0);
    }

    glm::vec3 octDecode(float u, float v) {
        glm::vec3 dir(u, v, 1.0f - std::abs(u) - std::abs(v));
        return glm::normalize(dir);
    }

    void blitTile(int col, int row, const std::vector<unsigned char>& pixels) {
        int atlasSize = gridRes * tileSize;
        for (int y = 0; y < tileSize; ++y) {
            int rowOffset = y * tileSize * 4;
            int destY = row * tileSize + y;
            int destRowOffset = (destY * atlasSize + col * tileSize) * 4;
            std::memcpy(&atlasPixels[destRowOffset], &pixels[rowOffset], tileSize * 4);
        }
    }

    void captureView(const glm::vec3& treeCenter, float boundingRadius, const glm::vec3& viewDir,
                     std::vector<unsigned char>& outPixels, InstancedModel* model) {
        glBindFramebuffer(GL_FRAMEBUFFER, captureFBO);
        glViewport(0, 0, tileSize, tileSize);

        glClearColor(0.0f, 0.0f, 0.0f, 0.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        GLStateFlags flags;
        flags.depthTest = true;
        GLState::applyState(flags);

        glm::vec3 eye = treeCenter + viewDir * boundingRadius * 2.0f;
        glm::vec3 up = std::abs(viewDir.y) > 0.99f ? glm::vec3(0, 0, 1) : glm::vec3(0, 1, 0);
        glm::mat4 view = glm::lookAt(eye, treeCenter, up);

        glm::mat4 proj = glm::ortho(-boundingRadius, boundingRadius, -boundingRadius,
                                    boundingRadius, 0.01f, boundingRadius * 4.0f);

        bakeShader->use();
        bakeShader->setMat4("view", view);
        bakeShader->setMat4("projection", proj);

        for (auto& mesh : model->instancedMeshes) {
            mesh.render(bakeShader, TextureState::firstFreeTextureID);
        }

        outPixels.resize(static_cast<size_t>(tileSize * tileSize * 4));

        glReadPixels(0, 0, tileSize, tileSize, GL_RGBA, GL_UNSIGNED_BYTE, outPixels.data());
    }

    void saveAtlas(const std::string& path) {
        int atlasSize = gridRes * tileSize;
        // stbi expects rows top-to-bottom; glReadPixels returns bottom-to-top,
        // so flip vertically before writing or your baked tree will be upside down.
        std::vector<unsigned char> flipped(atlasPixels.size());
        int rowBytes = atlasSize * 4;
        for (int y = 0; y < atlasSize; ++y) {
            std::memcpy(&flipped[y * rowBytes], &atlasPixels[(atlasSize - 1 - y) * rowBytes],
                        rowBytes);
        }
        stbi_write_png(path.c_str(), atlasSize, atlasSize, 4, flipped.data(), rowBytes);
    }

    void bakeTreeImposter(const glm::vec3 treeCenter, float boundingRadius, InstancedModel* model) {
        std::vector<unsigned char> pixels;

        for (int row = 0; row < gridRes; ++row) {
            for (int col = 0; col < gridRes; ++col) {
                float u = (static_cast<float>(col) + 0.5f) / static_cast<float>(gridRes);
                float v = (static_cast<float>(row) + 0.5f) / static_cast<float>(gridRes);
                glm::vec3 viewDir = octDecode(u * 2.0f - 1.0f, v * 2.0f - 1.0f);

                captureView(treeCenter, boundingRadius, viewDir, pixels, model);
                blitTile(col, row, pixels);
            }
        }
    }

    void cleanup() {
        glDeleteFramebuffers(1, &captureFBO);
        glDeleteTextures(1, &colorTexture);
        glDeleteRenderbuffers(1, &depthRBO);
        delete bakeShader;
        bakeShader = nullptr;
    }
};

class TerrainAssetFactory {
   public:
    HeightMapGenerator heightMapGenerator = HeightMapGenerator(TerrainConfig::seed);
    ImposterBaker baker;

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

    void bakeTreeImposters() {
        bakeTreeImposterIfMissing("trees", 0, "tree_imposter_0");
        bakeTreeImposterIfMissing("trees", 1, "tree_imposter_1");
    }

   private:
    void bakeTreeImposterIfMissing(const std::string& modelName, int index,
                                   const std::string& imposterName) {
        std::string path =
            Config::ProjectRootDir + "/" + AssetFilePath::terrainTextures + imposterName + ".png";
        if (std::filesystem::exists(path)) return;

        InstancedModel* model = ModelRegistry.getInstancedModel(modelName, index);

        glm::vec3 min = model->getMinCoordinates();
        glm::vec3 max = model->getMaxCoordinates();
        glm::vec3 center = (min + max) * 0.5f;
        glm::vec3 extent = max - min;
        float boundingRadius = std::max({extent.x, extent.y, extent.z}) * 0.5f;

        // Bake a single instance placed at the origin so treeCenter/boundingRadius (computed from
        // the model's own local-space AABB) line up with what gets rendered -- the real
        // world-placed instances get restored into instancedMeshes[*] every frame by
        // BatchRenderer::renderBatches()'s own cullInstances()/updateVisibleInstances() call.
        model->updateVisibleInstances({InstancedMeshVertex{glm::vec3(0.0f), glm::vec3(1.0f)}});

        baker.init();
        baker.bakeTreeImposter(center, boundingRadius, model);
        baker.saveAtlas(path);
        baker.cleanup();
    }
};