#include "BatchRenderer.hpp"

void createBatch(std::string batchID, ShaderProgram* shader) {
    batches.emplace_back({batchID, shader, ModelUniformVector{}, std:vector<UniformData>{}});
}

void renderBatches() {
    for (const auto& batch : batches) {
        batch.shader->use();
        for (const auto& uniform : batch.globalUniforms) {
            updateUniform(uniform);
        }
        for (const auto& model : batch.models) {
            for (const auto& uniform : model.second) {
                updateUniform(uniform);
            }
            model.first->render();
        }
    }
}

void BatchRenderer::updateUniform(const UniformData& uniform)
{
    if (std::holds_alternative<float>(uniform.value)) {
            shader->setFloat(uniform.name, uniform.value.f);
    }
    if (std::holds_alternative<int>(uniform.value)) {
            shader->setInt(uniform.name, uniform.value.i);
    }        
    if (std::holds_alternative<bool>(uniform.value)) {
            shader->setBool(uniform.name, uniform.value.b);
    }        
    if (std::holds_alternative<glm::vec2>(uniform.value)) {
            shader->setVec2(uniform.name, uniform.value.v2);
    }        
    if (std::holds_alternative<glm::vec3>(uniform.value)) {
            shader->setVec3(uniform.name, uniform.value.v3);
    }        
    if (std::holds_alternative<glm::vec4>(uniform.value)) {
            shader->setVec4(uniform.name, uniform.value.v4);
    }        
    if (std::holds_alternative<glm::mat4>(uniform.value)) {
            shader->setMat4(uniform.name, uniform.value.m4);  
    }
}