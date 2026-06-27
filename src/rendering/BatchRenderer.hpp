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

#include "InstancedModelUpdateable.hpp"
#include "Model.hpp"
#include "RenderLayer.hpp"
#include "UniformData.hpp"

class BatchRenderer {
   public:
    BatchRenderer() {}

    std::vector<RenderLayer> renderOrder = {RenderLayer::Skybox,  RenderLayer::Sun,
                                            RenderLayer::Terrain, RenderLayer::Objects,
                                            RenderLayer::Weather, RenderLayer::Projectiles};

    std::vector<UniformData> globalUniforms = {UniformData("biomeType", glm::vec3(0.0f), true),

                                               UniformData("viewPos", glm::vec3(0.0f), true),

                                               UniformData("projection", glm::mat4(1.0f), true),

                                               UniformData("view", glm::mat4(1.0f), true),

                                               UniformData("sunPosition", glm::vec3(0.0f), true),

                                               UniformData("worldMin", glm::vec3(0.0f), true),

                                               UniformData("worldMax", glm::vec3(0.0f), true),

                                               UniformData("globalMinHeight", 0.0f, true),

                                               UniformData("globalMaxHeight", 0.0f, true)};

    void renderBatches(double currentTime);
    void updateGlobalUniforms();
    void updateTextureUniform(TextureUniformData uniform, ShaderProgram* shader);
    void updateUniform(const UniformData& uniform, ShaderProgram* shader);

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

    int firstFreeTextureID = 0;
};
