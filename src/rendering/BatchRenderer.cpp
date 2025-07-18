#include "BatchRenderer.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/Model.hpp"

void BatchRenderer::createBatch(std::string batchID, ShaderProgram* shader) {
    batches.emplace_back(batchID, shader, ModelUniformVector{}, std::vector<UniformData>{});
}

// void BatchRenderer::renderBatches() {
//     std::cout << "=== BatchRenderer::renderBatches() START ===" << std::endl;
//     std::cout << "Total batches to render: " << batches.size() << std::endl;
//  
//     for (size_t batchIndex = 0; batchIndex < batches.size(); ++batchIndex) {
//         auto& batch = batches[batchIndex];
        
//         std::cout << "\n--- Rendering Batch " << (batchIndex + 1) << "/" << batches.size() << " ---" << std::endl;
//         std::cout << "Batch ID: '" << batch.batchID << "'" << std::endl;
//         std::cout << "Shader Program: " << (batch.shader ? "Valid" : "NULL") << std::endl;
//         std::cout << "Global uniforms count: " << batch.globalUniforms.size() << std::endl;
//         std::cout << "Models in batch: " << batch.modelRenderData.size() << std::endl;
        
//         if (!batch.shader) {
//             std::cout << "ERROR: Null shader for batch '" << batch.batchID << "', skipping..." << std::endl;
//             continue;
//         }
        
//         batch.shader->use();
//         std::cout << "Shader program activated" << std::endl;
        
//         // Process global uniforms
//         std::cout << "\nProcessing global uniforms:" << std::endl;
//         for (size_t uniformIndex = 0; uniformIndex < batch.globalUniforms.size(); ++uniformIndex) {
//             auto& uniform = batch.globalUniforms[uniformIndex];
//             std::cout << "  [" << (uniformIndex + 1) << "/" << batch.globalUniforms.size() << "] " 
//                       << "'" << uniform.name << "' (dirty: " << (uniform.isDirty ? "yes" : "no") << ")" << std::endl;
//             updateUniform(uniform, batch.shader);
//         }
        
//         // Process models and their uniforms
//         std::cout << "\nProcessing models:" << std::endl;
//         for (size_t modelIndex = 0; modelIndex < batch.modelRenderData.size(); ++modelIndex) {
//             auto& model = batch.modelRenderData[modelIndex];
            
//             std::cout << "  Model " << (modelIndex + 1) << "/" << batch.modelRenderData.size() 
//                       << " (" << (model.first ? "Valid" : "NULL") << ")" << std::endl;
//             std::cout << "    Model-specific uniforms: " << model.second.size() << std::endl;
            
//             if (!model.first) {
//                 std::cout << "    ERROR: Null model pointer, skipping..." << std::endl;
//                 continue;
//             }
            
//             // Process model-specific uniforms
//             for (size_t uniformIndex = 0; uniformIndex < model.second.size(); ++uniformIndex) {
//                 auto& uniform = model.second[uniformIndex];
//                 std::cout << "    [" << (uniformIndex + 1) << "/" << model.second.size() << "] " 
//                           << "'" << uniform.name << "' (dirty: " << (uniform.isDirty ? "yes" : "no") << ")" << std::endl;
//                 updateUniform(uniform, batch.shader);
//             }
            
//             std::cout << "    Rendering model..." << std::endl;
//             model.first->render();
//             std::cout << "    Model rendered successfully" << std::endl;
//         }
        
//         std::cout << "Batch '" << batch.batchID << "' completed successfully" << std::endl;
//     }
    
//     std::cout << "\n=== BatchRenderer::renderBatches() COMPLETE ===" << std::endl;
//     std::cout << "Total batches processed: " << batches.size() << std::endl;
// }

void BatchRenderer::updateCameraUniforms(const glm::mat4& viewMatrix, const glm::vec3& cameraForward) {
    for (auto& batch : batches) {
        for (auto uniform : batch.globalUniforms) {
            if (uniform.name == "view") uniform.value = viewMatrix;
            if (uniform.name == "viewPos") uniform.value = cameraForward;
        }
    }
}

void BatchRenderer::updateDisplayUniforms(const glm::mat4& projectionMatrix) {
        for (auto& batch : batches) {
        for (auto uniform : batch.globalUniforms) {
            if (uniform.name == "projection") uniform.value = projectionMatrix;
        }
    }
}

void BatchRenderer::renderBatches() {
    for (auto& batch : batches) {

        batch.shader->use();

        if (batch.batchID == "crosshair") {
            glDisable(GL_DEPTH_TEST);
            batch.modelRenderData[0].first->render();
            glEnable(GL_DEPTH_TEST);
        }

        if (batch.batchID == "model") {
            for (const auto& modelRenderData : batch.modelRenderData) {
                for (const auto& entry : modelRenderData.second) {
                    if (entry.name == "model") {
                        UniformData newData = UniformData(entry.name, modelRenderData.first->getModelMatrix());
                        updateUniform(newData, batch.shader);
                    }
                    if (entry.name == "inverseTranspose") {
                        modelRenderData.first->calculateInverseTranspose();
                        UniformData newData = UniformData(entry.name, modelRenderData.first->getInverseTranspose());
                        updateUniform(newData, batch.shader);
                    }
                }
                modelRenderData.first->render();
            }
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