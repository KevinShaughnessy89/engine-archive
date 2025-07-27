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

#pragma once

#include "core/PrecompiledHeader.hpp"

class Model;
class ShaderProgram;

using UniformValue = std::variant<
    int, 
    float, 
    glm::vec2, 
    glm::vec3, 
    glm::vec4, 
    glm::mat3, 
    glm::mat4
>;

struct UniformData {
    std::string name;
    UniformValue value;
    bool isDirty;
    UniformData(std::string name, UniformValue value, bool isDirty = true)
        :   name(name), value(value), isDirty(isDirty) {}
    UniformData() : name("null"), value(0), isDirty(false) {}
};

struct TextureUniformData {
    std::string name;
    GLuint value;
    bool isDirty;
    TextureUniformData(std::string name, GLuint textureID, bool isDirty = true)
        :   name(name), value(textureID), isDirty(isDirty) {}
    TextureUniformData() : name("null"), value(0), isDirty(false) {}
};

struct ModelUniform {
    Model* model;
    std::vector<UniformData> uniforms;
};

using ModelUniformVector = std::vector<ModelUniform>;

struct ShaderBatch {
    std::string batchID;
    ShaderProgram* shader;
    ModelUniformVector modelRenderData;
    std::vector<UniformData> globalUniforms;
    std::vector<TextureUniformData> globalTextures;

    ShaderBatch() : batchID(""), shader(nullptr),
                    modelRenderData(ModelUniformVector{}), 
                    globalUniforms(std::vector<UniformData>{}) {}
                    
    ShaderBatch(const std::string& batchID, ShaderProgram* shader) : batchID(batchID), shader(shader) {}
    ShaderBatch(std::string& batchID, ShaderProgram* shader,
                ModelUniformVector modelRenderData, 
                std::vector<UniformData> globalUniforms) 
        :   batchID(batchID), shader(shader), modelRenderData(modelRenderData), globalUniforms(globalUniforms) {}

    template<typename ... UniformArgs>
    void setModelUniforms(Model* model, UniformArgs&&... values)
    {
        (setModelUniform(model, values), ...);
    }

    template <typename T>
    void setModelUniform(Model* model, std::pair<std::string, T> value)
    {
        auto modelUniformIt = std::find_if(modelRenderData.begin(), modelRenderData.end(), 
                [&](const auto& entry) {
                    return entry.model == model;
                });

        if (modelUniformIt != modelRenderData.end()) {
            auto uniformIt = std::find_if(modelUniformIt->uniforms.begin(), modelUniformIt->uniforms.end(), 
                    [&](const auto& uniform) {
                        return value.first == uniform.name;
                    });

            if (uniformIt != modelUniformIt->uniforms.end()) {
                std::cout << "Error: attempting to set existant uniform" << std::endl;
            } else {
                modelUniformIt->uniforms.emplace_back(value.first, value.second, false);
            }
        } else {
            modelRenderData.emplace_back(ModelUniform{model, std::vector<UniformData>{{value.first, value.second, false}}});
        }
    }

    template<typename ... UniformArgs>
    void setGlobalUniforms(UniformArgs&&... values)
    {
            (setGlobalUniform(values.first, values.second), ...);
    }

    template <typename T>
    void setGlobalUniform(std::string& name, const T& value) {
        auto globalIt = std::find_if(globalUniforms.begin(), globalUniforms.end(), 
                [&](const auto& uniform) {
                    return uniform.name == name;
                });
        if (globalIt != globalUniforms.end()) {
            std::cout << "Error: attempting to add existant texture" << std::endl;
        } else {
            globalUniforms.emplace_back(name, value, false);
        }
    }

    template<typename ... UniformArgs>
    void setGlobalTextures(UniformArgs&&... values)
    {
            (setGlobalTexture(values.first, values.second), ...);
    }

    void setGlobalTexture(std::string& name, const GLuint value) {
        auto globalIt = std::find_if(globalTextures.begin(), globalTextures.end(), 
                [&](const auto& texture) {
                    return texture.name == name;
                });
        if (globalIt != globalTextures.end()) {
            std::cout << "Error: attempting to add existant texture" << std::endl;
        } else {
            globalTextures.emplace_back(name, value, false);
        }
    }
};

class BatchRenderer {
    public:
        BatchRenderer() {}

        void createBatch(std::string batchID, ShaderProgram* shader);

        template<typename... UniformArgs>
        void addGlobalUniforms(const std::string& batchID, UniformArgs&&... values) {
            auto it = std::find_if(batches.begin(), batches.end(),
                        [&batchID](const auto& entry) {
                            return batchID == entry.batchID;
            });
            if (it != batches.end()) {
                it->setGlobalUniforms(std::forward<UniformArgs>(values)...);
            } else {
                std::cout << "Error: attempting to add global uniforms to batch that doesn't exist" << std::endl; 
            }
        }

        template<typename... UniformArgs>
        void addModelUniforms(const std::string& batchID, Model* model, UniformArgs&&... values) {
            auto it = std::find_if(batches.begin(), batches.end(),
                        [&batchID](const auto entry) {
                           return batchID == entry.batchID;
            });
            if (it != batches.end()) {
                it->setModelUniforms(model, std::forward<UniformArgs>(values)...);
            } else {
                std::cout << "Error: attempting to add model uniforms to batch that doesn't exist" << std::endl;
            }
        }

        template<typename... UniformArgs>
        void addTextureUniforms(const std::string& batchID, UniformArgs&&... values) {
            auto it = std::find_if(batches.begin(), batches.end(),
                        [&batchID](const auto entry) {
                           return batchID == entry.batchID;
            });
            if (it != batches.end()) {
                it->setGlobalTextures(std::forward<UniformArgs>(values)...);
            } else {
                std::cout << "Error: attempting to add texture uniforms to batch that doesn't exist" << std::endl;
            }
        }
        
        
        void renderBatches();
        void updateCameraUniforms(const glm::mat4& viewMatrix, const glm::vec3& cameraForward);
        void updateDisplayUniforms(const glm::mat4& projectionMatrix);
        void updateTextureUniform(TextureUniformData uniform, ShaderProgram* shader);
        void updateUniform(UniformData& uniform, ShaderProgram* shader);
        void setCrosshairUniforms(const ShaderBatch& batch);

        void init();
        void initializeFramebuffer();
        void initializeQuad();
        void drawQuad();
        void renderWithBlur();
        void extractBright();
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

        int textureId = 0;

    private:
        std::vector<ShaderBatch> batches;
};