#pragma once
#include "core/PrecompiledHeader.hpp"
#include "core/Core.hpp"
#include "core/EventHandler.hpp"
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

#include "BatchRendererStructs.hpp"
#include "InstancedModelUpdateable.hpp"
#include "ModelUpdateable.hpp"


struct ShaderBatch {
    std::string batchID;
    ShaderProgram* shader;
    std::vector<UniformData> globalUniforms;
    std::vector<TextureUniformData> globalTextures;
    std::vector<ModelUpdateable*> models;
    std::vector<InstancedModelUpdateable*> instancedModels;

    ShaderBatch() : batchID(""), shader(nullptr), globalUniforms(std::vector<UniformData>{}) {}

    ShaderBatch(const std::string& batchID, ShaderProgram* shader)
        : batchID(batchID), shader(shader) {}
    ShaderBatch(std::string& batchID, ShaderProgram* shader,
                std::vector<UniformData> globalUniforms)
        : batchID(batchID), shader(shader), globalUniforms(globalUniforms) {}

    template <typename T>
    void setGlobalUniform(std::string& name, const T& value) {
        auto globalIt = std::find_if(globalUniforms.begin(), globalUniforms.end(),
                                     [&](const auto& uniform) { return uniform.name == name; });
        if (globalIt != globalUniforms.end()) {
            std::cout << "Error: attempting to add existant texture" << std::endl;
        } else {
            globalUniforms.emplace_back(name, value, false);
        }
    }

    template <typename... UniformArgs>
    void setGlobalUniforms(UniformArgs&&... values) {
        (setGlobalUniform(values.first, values.second), ...);
    }

    template <typename... UniformArgs>
    void setGlobalTextures(UniformArgs&&... values) {
        (setGlobalTexture(values.first, values.second), ...);
    }

    void setGlobalTexture(std::string& name, const GLuint value) {
        auto globalIt = std::find_if(globalTextures.begin(), globalTextures.end(),
                                     [&](const auto& texture) { return texture.name == name; });
        if (globalIt != globalTextures.end()) {
            std::cout << "Error: attempting to add existant texture" << std::endl;
        } else {
            globalTextures.emplace_back(name, value, false);
        }
    }

    void addModelToBatch(std::string batchID, ModelUpdateable* model) { models.push_back(model); }
    void addModelToBatch(std::string batchID, InstancedModelUpdateable* model) {
        instancedModels.push_back(model);
    }

    void removeModelFromBatch(std::string batchID, ModelUpdateable* model) {
        auto it = std::find(models.begin(), models.end(), model);
        if (it != models.end()) {
            models.erase(it);
        }
    }
};

class BatchRenderer {
   public:
    BatchRenderer() {}

    std::vector<std::string> renderOrder = {"skybox",         "sun",           "terrain",
                                            "dynamicObjects", "staticObjects", "weather",
                                            "projectiles",    "enemyObjects"};

    void createBatch(std::string batchID, ShaderProgram* shader);

    template <typename... UniformArgs>
    void addGlobalUniforms(const std::string& batchID, UniformArgs&&... values) {
        auto it = std::find_if(batches.begin(), batches.end(), [&batchID](const auto& entry) {
            return batchID == entry.second.batchID;
        });
        if (it != batches.end()) {
            it->second.setGlobalUniforms(std::forward<UniformArgs>(values)...);
        } else {
            std::cout << "Error: attempting to add global uniforms to batch that doesn't exist"
                      << std::endl;
        }
    }

    template <typename... UniformArgs>
    void addTextureUniforms(const std::string& batchID, UniformArgs&&... values) {
        auto it = std::find_if(batches.begin(), batches.end(), [&batchID](const auto& entry) {
            return batchID == entry.second.batchID;
        });
        if (it != batches.end()) {
            it->second.setGlobalTextures(std::forward<UniformArgs>(values)...);
        } else {
            std::cout << "Error: attempting to add texture uniforms to batch that doesn't exist"
                      << std::endl;
        }
    }

    void renderBatches(double currentTime);
    void updateTextureUniform(TextureUniformData uniform, ShaderProgram* shader);
    void updateUniform(UniformData& uniform, ShaderProgram* shader);
    void addModelToBatch(std::string batchID, ModelUpdateable* model) {
        if (batches.find(batchID) != batches.end()) {
            batches[batchID].addModelToBatch(batchID, model);
        }
    }
    void addModelToBatch(std::string batchID, InstancedModelUpdateable* model) {
        if (batches.find(batchID) != batches.end()) {
            batches[batchID].addModelToBatch(batchID, model);
        }
    }
    void removeModelFromBatch(std::string batchID, ModelUpdateable* model) {
        if (batches.find(batchID) != batches.end()) {
            batches[batchID].removeModelFromBatch(batchID, model);
        }
    }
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

    void chunkEvent();

   private:
    std::unordered_map<std::string, ShaderBatch> batches;
};
