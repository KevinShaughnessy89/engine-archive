#include "BatchRenderer.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/Model.hpp"

void BatchRenderer::createBatch(std::string batchID, ShaderProgram* shader) {
    batches.emplace_back(batchID, shader, ModelUniformVector{}, std::vector<UniformData>{});
}

void BatchRenderer::renderBatches() {
    for (auto& batch : batches) {
        batch.shader->use();
        for (auto& uniform : batch.globalUniforms) {
            updateUniform(uniform, batch.shader);
        }
        for (auto& model : batch.modelRenderData) {
            for (auto& uniform : model.second) {
                updateUniform(uniform, batch.shader);
            }
            model.first->render();
        }
    }
}

void BatchRenderer::updateUniform(UniformData& uniform, ShaderProgram* shader)
{
    if (std::holds_alternative<float>(uniform.value)) {
            shader->setFloat(uniform.name, std::get<float>(uniform.value));
    }
    if (std::holds_alternative<int>(uniform.value)) {
            shader->setInt(uniform.name, std::get<int>(uniform.value));
    }        
    if (std::holds_alternative<glm::vec2>(uniform.value)) {
            shader->setVec2(uniform.name, std::get<glm::vec2>(uniform.value));
    }        
    if (std::holds_alternative<glm::vec3>(uniform.value)) {
            shader->setVec3(uniform.name, std::get<glm::vec3>(uniform.value));
    }        
    if (std::holds_alternative<glm::vec4>(uniform.value)) {
            shader->setVec4(uniform.name, std::get<glm::vec4>(uniform.value));
    }        
    if (std::holds_alternative<glm::mat3>(uniform.value)) {
            shader->setMat3(uniform.name, std::get<glm::mat3>(uniform.value));  
    }
    if (std::holds_alternative<glm::mat4>(uniform.value)) {
            shader->setMat4(uniform.name, std::get<glm::mat4>(uniform.value));  
    }
}