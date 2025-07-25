//#define ENABLE_LOGGING

#include "BatchRenderer.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/Model.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "environment/ChunkManager.hpp"
#include "common/log.hpp"

void BatchRenderer::createBatch(std::string batchID, ShaderProgram* shader) {
    batches.emplace_back(batchID, shader, ModelUniformVector{}, std::vector<UniformData>{});
}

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
    std::ostringstream oss;
    oss << "Updating " << name << " : ";

    if (std::holds_alternative<int>(value)) {
        int v = std::get<int>(value);
        oss << v;
    }
    else if (std::holds_alternative<float>(value)) {
        float v = std::get<float>(value);
        oss << v;
    }
    else if (std::holds_alternative<glm::vec2>(value)) {
        glm::vec2 v = std::get<glm::vec2>(value);
        oss << v.x << ", " << v.y;
    }
    else if (std::holds_alternative<glm::vec3>(value)) {
        glm::vec3 v = std::get<glm::vec3>(value);
        oss << v.x << ", " << v.y << ", " << v.z;
    }
    else if (std::holds_alternative<glm::vec4>(value)) {
        glm::vec4 v = std::get<glm::vec4>(value);
        oss << v.x << ", " << v.y << ", " << v.z << ", " << v.w;
    }
    else if (std::holds_alternative<glm::mat3>(value)) {
        glm::mat3 m = std::get<glm::mat3>(value);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                oss << m[col][row];
                if (col < 2) oss << ", ";
            }
            if (row < 2) oss << " | ";
        }
    }
    else if (std::holds_alternative<glm::mat4>(value)) {
        glm::mat4 m = std::get<glm::mat4>(value);
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                oss << m[col][row];
                if (col < 3) oss << ", ";
            }
            if (row < 3) oss << " | ";
        }
    }
    else {
        oss << "Unknown type";
    }

    LOG_SKIP(oss.str(), 1);  // unified single call with full message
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

    for (auto& batch : batches) {

        batch.shader->use();

        LOG_SKIP("Batch ID: " << batch.batchID << std::endl, 3);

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
                glm::vec3 cameraPos = Camera.getCameraPosition();
                newData.value = cameraPos;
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
            updateUniform(newData, batch.shader);
        }

        // GLOBAL TEXTURES
        textureId = 0;
        for (const auto& texture : batch.globalTextures) {
            updateTextureUniform(texture, batch.shader);
        }

        if (batch.batchID == "dynamicObjects" || (batch.batchID.substr(0, 7) == "terrain" || batch.batchID == "skybox")) {
            for (const auto& modelUniform : batch.modelRenderData) {
                for (const auto& entry : modelUniform.uniforms) {
                    if (entry.name == "inverseTranspose") {
                        modelUniform.model->calculateInverseTranspose();
                        UniformData newInverseTranspose = UniformData(entry.name, modelUniform.model->getInverseTranspose()); 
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
                    }
                }
                // debug(); 
                if (batch.batchID == "skybox") {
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

void BatchRenderer::updateUniform(UniformData& uniform, ShaderProgram* shader) {
   
    printVariant(uniform.name, uniform.value);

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