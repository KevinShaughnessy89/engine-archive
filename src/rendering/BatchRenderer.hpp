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
    UniformData(std::string name, UniformValue value, bool isDirty)
        :   name(name), value(value), isDirty(isDirty) {}
};

using ModelUniformVector = std::vector<std::pair<Model*, std::vector<UniformData>>>;
struct ShaderBatch {
    std::string batchID;
    ShaderProgram* shader;
    ModelUniformVector modelRenderData;
    std::vector<UniformData> globalUniforms;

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
        auto modelPairIt = std::find_if(modelRenderData.begin(), modelRenderData.end(), 
                [&](const auto& entry) {
                    const auto& [first, second] = entry;
                    return first == model;
                });

        if (modelPairIt != modelRenderData.end()) {
            auto uniformIt = std::find_if(modelPairIt->second.begin(), modelPairIt->second.end(), 
                    [&](const auto& uniform) {
                        return value.first == uniform.name;
                    });

            if (uniformIt != modelPairIt->second.end()) {
                std::cout << "Error: attempting to set existant uniform" << std::endl;
            } else {
                modelPairIt->second.emplace_back(value.first, value.second, false);
            }
        } else {
            modelRenderData.emplace_back(std::make_pair(model, std::vector<UniformData>{{value.first, value.second, false}}));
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
            std::cout << "Error: attempting to set existant uniform" << std::endl;
        } else {
            globalUniforms.emplace_back(name, value, false);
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
                        [&batchID](const auto entry) {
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
        
        void renderBatches();
        void updateUniform(UniformData& uniform, ShaderProgram* shader);

    private:
        std::vector<ShaderBatch> batches;
};