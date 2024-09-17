#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/UniformManager.hpp"

using std::vector<std::pair<Model*, std::vector<UniformData>> = ModelUniformVector;


struct ShaderBatch {
    std::string batchID;
    ShaderProgram* shader;
    ModelUniformVector models;
    std::vector<UniformData> globalUniforms;

    ShaderBatch(const std:string& batchID, ShaderProgram* shader) : batchID(batchID), shader(shader) {}

    template<typename ... UniformArgs>
    void setModelUniforms(Model* model, UniformArgs&&... uniformValues) 
    {
        (setModelUniform(model, std::forward<UniformArgs>(uniformValues)), ...)
    }

    template <typename T>
    void setModelUniform(Model* model, const std::string name&, const T& value) {
        auto modelIt = std::find_if(modelUniforms.begin(), modelUniforms.end(), 
                [model](const auto& pair) {
                    return pair.first == model;
                });
        if (modelIt != modelUniforms.end()) {
            auto uniformIt = std::find_if(modelIt->second.begin(), modelIt->second.end(), 
                    [name](const auto& searchName) {
                        return name == searchName;
                    });
            if (uniformIt != modelIt->second.end()) {
                std::cout << "Error: attempting to set existant uniform" << std::endl;
            } else {
                modelit->second.emplace_back( {name, false, value});
            }
        }
    }

    template<typename ... UniformArgs>
    void setGlobalUniforms(std::string batchID, UniformArgs&&... uniformValues) 
    {
        (setGlobalUniform(std::forward<UniformArgs>(uniformValues)), ...)
    }

    template <typename T>
    void setGlobalUniform(Model* model, const std::string name&, const T& value) {
        auto globalIt = std::find_if(globalUniforms.begin(), globalUniforms.end(), 
                [name](const auto& uniform) {
                    return uniform.name == name;
                });
        if (globalIt != globalUniforms.end()) {
            std::cout << "Error: attempting to set existant uniform" << std::endl;
        } else {
            globalUniforms.emplace_back( {name, false, value});
        }
    }

    void setGlobalUniform() {

    }
};

class BatchRenderer {
    public:
        BatchRenderer() {}

        void createBatch(std::string batchID, ShaderProgram* shader);

        template<typename... UniformPair>
        void addGlobalUniforms(const std::string& batchID, UniformPair&&... uniformPairs) {
            auto it = std::find_if(batches.begin(), batches.end()
                        [batchID](const auto entry) {
                            return id == entry.ID
            });
            if (it != batches.end()) {
                it->setGlobalUniform(std::forward<UniformPair>(uniformPairs)...);
            } else {
                std::cout << "Error: attempting to add global uniforms to batch that doesn't exist" << std::endl; 
            }
        }

        template<typename... UniformPair>
        void addModelUniforms(const std::string& batchID, Model* model, UniformPair&&... uniformPairs) {
            auto it = std::find_if(batches.begin(), batches.end()
                        [batchID](const auto entry) {
                            return id == entry.ID
            });
            if (it != batches.end()) {
                it->setModelUniform(model, std::forward<UniformPair>(uniformPairs)...);
            } else {
                std::cout << "Error: attempting to add model uniforms for batch that doesn't exist" << std::endl;
            }
        }
        
        void renderBatches();
        void updateUniform(const UniformData& uniform)

    private:
        std::vector<ShaderBatch> batches;
};