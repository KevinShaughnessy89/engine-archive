#pragma once
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"

/*
 * BatchRenderer - A batch rendering system for efficient OpenGL rendering
 *
 * This system groups rendering operations by shader program to minimize state changes
 * and improve performance. It manages shader batches, each containing:
 * - A shader program
 * - Models to render with that shader
 * - Per-model uniform data
 * - Global uniform data shared across all models in the batch
 *
 * Key features:
 * - Template-based uniform setting for type safety
 * - Automatic grouping of models by shader
 * - Dirty flag tracking for efficient uniform updates
 * - Variadic template support for setting multiple uniforms at once
 *
 * Usage:
 * 1. Create batches with createBatch()
 * 2. Add global uniforms with addGlobalUniforms()
 * 3. Add model-specific uniforms with addModelUniforms()
 * 4. Call renderBatches() to render all batches efficiently
 */

#include "Model.hpp"
#include "RenderLayer.hpp"
#include "UniformData.hpp"
#include "UniformUpdater.hpp"
#include "environment/HeightMapGenerator.hpp"

struct ChunkVertexCache {
    std::vector<glm::vec3> vertices;
    int numChunks = 0;
};

class BatchRenderer {
   public:
    BatchRenderer() {}

    UniformUpdater uniformUpdater;
    HeightMapGenerator heightMapGenerator;
    std::vector<RenderLayer> renderOrder = {RenderLayer::Skybox,  RenderLayer::Sun,
                                            RenderLayer::Terrain, RenderLayer::Objects,
                                            RenderLayer::Weather, RenderLayer::Projectiles};

    void renderBatches(double currentTime);

    void init();
    void updateFramebufferWindowSize();
    void initializeFramebuffer();
    void initializeQuad();
    void drawQuad();
    void renderWithBlur();
    void combine();
    void blur();
    int windowWidth;
    int windowHeight;
    GLuint rbo;
    GLuint quadVAO, quadVBO;
    GLuint sceneFBO, brightFBO, sceneTex, brightTex;
    GLuint pingpongFBO[2], pingpongTex[2];
    bool horizontal = true;

    void setWindowHeight(int height) { this->windowHeight = height; };
    void setWindowWidth(int width) { this->windowWidth = width; };

    bool shouldFrustrumCull(Model* model);
    std::array<glm::vec4, 6> getFrustrumPlanes();
    bool shouldOccludeCull(Model* model);
    bool aabbOutsidePlane(const glm::vec4& plane, const glm::vec3& min, const glm::vec3& max);
};
