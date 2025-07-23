#include "BatchRenderer.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/Model.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "environment/ChunkManager.hpp"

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
//             auto& modelUniform = batch.modelRenderData[modelIndex];
            
//             std::cout << "  Model " << (modelIndex + 1) << "/" << batch.modelRenderData.size() 
//                       << " (" << (modelUniform.model ? "Valid" : "NULL") << ")" << std::endl;
//             std::cout << "    Model-specific uniforms: " << modelUniform.uniforms.size() << std::endl;
            
//             if (!modelUniform.model) {
//                 std::cout << "    ERROR: Null model pointer, skipping..." << std::endl;
//                 continue;
//             }
            
//             // Process model-specific uniforms
//             for (size_t uniformIndex = 0; uniformIndex < modelUniform.uniforms.size(); ++uniformIndex) {
//                 auto& uniform = modelUniform.uniforms[uniformIndex];
//                 std::cout << "    [" << (uniformIndex + 1) << "/" << modelUniform.uniforms.size() << "] " 
//                           << "'" << uniform.name << "' (dirty: " << (uniform.isDirty ? "yes" : "no") << ")" << std::endl;
//                 updateUniform(uniform, batch.shader);
//             }
            
//             std::cout << "    Rendering model..." << std::endl;
//             modelUniform.model->render();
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

void debug() {


    float vertices[] = {
    -0.5f, -0.5f, 0.0f,
     0.5f, -0.5f, 0.0f,
     0.0f,  0.5f, 0.0f
    };

    GLuint vao, vbo;
    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);

    glBindVertexArray(vao);
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, sizeof(vertices), vertices, GL_STATIC_DRAW);

    // layout (location = 0) in vec3 aPos;
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);

    // Use your debug shader
    glBindVertexArray(vao);
    glDrawArrays(GL_TRIANGLES, 0, 3);

    // Optional: clean up immediately
    glDeleteVertexArrays(1, &vao);
    glDeleteBuffers(1, &vbo);

}

void printVariant(const std::string& name, const UniformValue& value) {
    std::cout << "Updating " << name << " : ";

    if (std::holds_alternative<int>(value)) {
        int v = std::get<int>(value);
        std::cout << v;
    }
    else if (std::holds_alternative<float>(value)) {
        float v = std::get<float>(value);
        std::cout << v;
    }
    else if (std::holds_alternative<glm::vec2>(value)) {
        glm::vec2 v = std::get<glm::vec2>(value);
        std::cout << v.x << ", " << v.y;
    }
    else if (std::holds_alternative<glm::vec3>(value)) {
        glm::vec3 v = std::get<glm::vec3>(value);
        std::cout << v.x << ", " << v.y << ", " << v.z;
    }
    else if (std::holds_alternative<glm::vec4>(value)) {
        glm::vec4 v = std::get<glm::vec4>(value);
        std::cout << v.x << ", " << v.y << ", " << v.z << ", " << v.w;
    }
    else if (std::holds_alternative<glm::mat3>(value)) {
        glm::mat3 m = std::get<glm::mat3>(value);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                std::cout << m[col][row];
                if (col < 2) std::cout << ", ";
            }
            if (row < 2) std::cout << " | ";
        }
    }
    else if (std::holds_alternative<glm::mat4>(value)) {
        glm::mat4 m = std::get<glm::mat4>(value);
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                std::cout << m[col][row];
                if (col < 3) std::cout << ", ";
            }
            if (row < 3) std::cout << " | ";
        }
    }
    else {
        std::cout << "Unknown type";
    }

    std::cout << std::endl;
}


void BatchRenderer::setCrosshairUniforms(const ShaderBatch& batch) {

    bool printVariantToggle = false;

    for (const auto& uniform : batch.globalUniforms) {
        UniformData newData = UniformData(uniform.name, uniform.value);
        if (printVariantToggle) printVariant(uniform.name, uniform.value);
        updateUniform(newData, batch.shader);
    }
    for (const auto& modelUniform : batch.modelRenderData) {
        for (const auto& entry : modelUniform.uniforms) {
            UniformData newData = UniformData(entry.name, entry.value);
            if (printVariantToggle) printVariant(entry.name, entry.value);
            updateUniform(newData, batch.shader);
        }
    }
}

void BatchRenderer::renderBatches() {

    bool printVariantToggle = false;

    for (auto& batch : batches) {

        batch.shader->use();

        if (printVariantToggle) { std::cout << "rendering BATCH ID: " << batch.batchID << std::endl; }

        if (batch.batchID == "crosshair") {
            glDisable(GL_DEPTH_TEST);
            setCrosshairUniforms(batch);
            batch.modelRenderData[0].model->render(batch.shader, this->textureId);
            glEnable(GL_DEPTH_TEST);
            continue;
        }

        // GLOBAL UNIFORMS
        for (const auto& uniform : batch.globalUniforms) {
            UniformData newData;
            newData.name = uniform.name;
            if (uniform.name == "biomeType") {
                newData.value = uniform.value;
           }
            else if (uniform.name == "viewPos") {
                newData.value = Camera.getCameraForward();
            }
            else if (uniform.name == "projection") {
                newData.value = Display.getPerspectiveMatrix();
            }
            else if (uniform.name == "view") {
                newData.value = Camera.getViewMatrix();
            }
            else {
                newData.value = uniform.value;
            }
            if (printVariantToggle) printVariant(newData.name, newData.value);
            updateUniform(newData, batch.shader);
        }

        // GLOBAL TEXTURES
        textureId = 0;
        for (const auto& texture : batch.globalTextures) {
            updateTextureUniform(texture, batch.shader);
        }

        if (batch.batchID == "dynamicObjects" || (batch.batchID.substr(0, 7) == "terrain" || batch.batchID == "skybox")) {
            if (printVariantToggle) { std::cout << "rendering object" << std::endl; }
            for (const auto& modelUniform : batch.modelRenderData) {
                for (const auto& entry : modelUniform.uniforms) {
                    if (entry.name == "inverseTranspose") {
                        modelUniform.model->calculateInverseTranspose();
                        UniformData newInverseTranspose = UniformData(entry.name, modelUniform.model->getInverseTranspose()); 
                        if (printVariantToggle) printVariant(newInverseTranspose.name, newInverseTranspose.value);
                        updateUniform(newInverseTranspose, batch.shader);
                    }
                    if (entry.name == "model") {
                        UniformData newModelMatrix;
                        if (batch.batchID == "skybox") {
                            newModelMatrix = UniformData(entry.name, modelUniform.model->getModelMatrix());
                        } else {
                            newModelMatrix = UniformData(entry.name, modelUniform.model->getModelMatrix());
                        }
                        updateUniform(newModelMatrix, batch.shader);
                        if (printVariantToggle) printVariant(newModelMatrix.name, newModelMatrix.value);
                    }
                }
                // debug(); 
                if (batch.batchID == "skybox") {
                    if (printVariantToggle) { std::cout << "rendering skybox" << std::endl; }
                    glDepthFunc(GL_LEQUAL);
                    glDisable(GL_CULL_FACE);
                    modelUniform.model->render(batch.shader, this->textureId);
                    glEnable(GL_CULL_FACE);
                    glDepthFunc(GL_LESS);
                    continue;
                }

                modelUniform.model->render(batch.shader, this->textureId);       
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

void BatchRenderer::updateTextureUniform(TextureUniformData uniform, ShaderProgram* shader) {
    // std::cout << "Updating texture uniform: " << uniform.name << std::endl;
    // std::cout << "Texture ID: " << this->textureId << std::endl;
    // std::cout << "Texture value: " << uniform.value << std::endl;
    // std::cout << "Shader ID: " << shader->ID << std::endl;

    glActiveTexture(GL_TEXTURE0 + this->textureId);
    glBindTexture(GL_TEXTURE_2D, uniform.value);
    shader->setInt(uniform.name, this->textureId);
    this->textureId++;

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cout << "OpenGL Error: " << err << std::endl;
    }   

}