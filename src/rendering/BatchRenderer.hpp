#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/UniformManager.hpp"

using UniformValue = std::variant<
    int, 
    float, 
    glm::vec2, 
    glm::vec3, 
    glm::vec4, 
    glm::mat3, 
    glm::mat4
>;

struct ShaderBatch {
    std::string batchID;
    ShaderProgram* shader;
    std::vector<Model*> models;
    std::unordered_map<std::string, UniformValue> uniforms;

    template<typename ... UniformPair>
    ShaderBatch(std::string batchID, ShaderProgram* shader, 
                std::vector<Model*> models, UniformPair&&... uniformPairs) 
        :   batchID(batchID), shader(shader),
            models(std::move(models))
    {
        (setUniform(std::forward<UniformPairs>(uniformPairs)), ...)
    }

    template <typename T>
    void setUniform(const std::string name&, const T& value) {
        uniforms[name] = value;
    }
}

class BatchRenderer {
    public:
        BatchRenderer() {}

        template<typename ... UniformPair>
        void createBatch();

        void addModel(std::string batchID, Model* model);
        void renderBatch();


    private:
        std::vector<ShaderBatch> batches;
        UniformManager uniformManager;
};