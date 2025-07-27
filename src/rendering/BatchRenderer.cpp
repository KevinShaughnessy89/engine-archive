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

void BatchRenderer::init() {
    initializeFramebuffer();
    initializeQuad();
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

glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);   
glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); 
glEnable(GL_DEPTH_TEST);
glViewport(0, 0, windowWidth, windowHeight);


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

    // ShaderProgram* pass = Display.getPassThroughShader();

    // pass->use();
    // glBindFramebuffer(GL_FRAMEBUFFER, 0);
    // glViewport(0, 0, windowWidth, windowHeight);
    // glClear(GL_COLOR_BUFFER_BIT);
    // glDisable(GL_DEPTH_TEST);

    // glActiveTexture(GL_TEXTURE0);
    // glBindTexture(GL_TEXTURE_2D, sceneTex); // or whatever texture you want to display
    // pass->setInt("screenTex", 0);
    // drawQuad();

    // glDisable(GL_BLEND);
    renderWithBlur();
    // glEnable(GL_BLEND);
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

void BatchRenderer::initializeQuad() {
    float quadVertices[] = {
        // positions   // texCoords
        -1.0f,  1.0f,   0.0f, 1.0f,
        -1.0f, -1.0f,   0.0f, 0.0f,
        1.0f, -1.0f,   1.0f, 0.0f,

        -1.0f,  1.0f,   0.0f, 1.0f,
        1.0f, -1.0f,   1.0f, 0.0f,
        1.0f,  1.0f,   1.0f, 1.0f
    };

    glGenVertexArrays(1, &quadVAO);
    glGenBuffers(1, &quadVBO);

    glBindVertexArray(quadVAO);
    glBindBuffer(GL_ARRAY_BUFFER, quadVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(quadVertices), quadVertices, GL_STATIC_DRAW);

    // Positions
    glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)0);
    glEnableVertexAttribArray(0);

    // Texture Coords
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 4 * sizeof(float), (void*)(2 * sizeof(float)));
    glEnableVertexAttribArray(1);

    glBindVertexArray(0); // Unbind

}

void BatchRenderer::drawQuad() {
    glBindVertexArray(quadVAO);

    glDrawArrays(GL_TRIANGLES, 0, 6);
    glBindVertexArray(0);
}


void BatchRenderer::initializeFramebuffer() {
    // Scene framebuffer - just stores the rendered scene
    glGenFramebuffers(1, &sceneFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);

    glGenTextures(1, &sceneTex);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    std::cout << "window: " << windowWidth << " " << windowHeight << std::endl;
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, windowWidth, windowHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex, 0);

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cout << "OpenGL error after texture setup: " << std::hex << err << std::endl;
    }
    // Add depth for scene rendering
    glGenRenderbuffers(1, &rbo);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, windowWidth, windowHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_STENCIL_ATTACHMENT, GL_RENDERBUFFER, rbo);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cout << "Framebuffer incomplete! Status code: 0x" << std::hex << status << std::endl;
    } else{ 
        std::cout << "Framebuffer status code: 0x" << std::hex << status << std::endl;
    }

    // Bright extraction framebuffer - stores extracted bright parts
    glGenFramebuffers(1, &brightFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, brightFBO);

    glGenTextures(1, &brightTex);
    glBindTexture(GL_TEXTURE_2D, brightTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, windowWidth, windowHeight, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, brightTex, 0);

    glGenFramebuffers(2, pingpongFBO);
    glGenTextures(2, pingpongTex);
    for (int i = 0; i < 2; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
        glBindTexture(GL_TEXTURE_2D, pingpongTex[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, windowWidth, windowHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pingpongTex[i], 0);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void BatchRenderer::renderWithBlur() {
    extractBright();
    blur();
    combine();
}

void BatchRenderer::extractBright() {

    glBindFramebuffer(GL_FRAMEBUFFER, brightFBO);
    glClear(GL_COLOR_BUFFER_BIT);
    glViewport(0, 0, windowWidth, windowHeight);

    ShaderProgram* extractBrightShader = Display.getExtractBrightShader();

    extractBrightShader->use();
    // 3. Bind input HDR color texture from scene
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    extractBrightShader->setInt("sceneTex", 0);

    drawQuad();
}

void BatchRenderer::blur() {

    ShaderProgram* blurShader = Display.getBlurShader();

    blurShader->use();

    bool firstIteration = true;
    int blurPasses = 10;
    for (int i = 0; i < blurPasses; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[horizontal]);
        glViewport(0, 0, windowWidth, windowHeight);
        glClear(GL_COLOR_BUFFER_BIT);
        blurShader->setBool("horizontal", horizontal);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, firstIteration ? brightTex : pingpongTex[!horizontal]);
        blurShader->setInt("image", 0);
        drawQuad(); // draws with current shader and texture

        horizontal = !horizontal;
        if (firstIteration) firstIteration = false;
    }

}

void BatchRenderer::combine() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glViewport(0, 0, windowWidth, windowHeight);

    ShaderProgram* combineShader = Display.getCombineShader();
    combineShader->use();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex); // original scene
    combineShader->setInt("sceneTex", 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, pingpongTex[!horizontal]); // final blurred bloom
    combineShader->setInt("bloomBlur", 1);

    drawQuad();
}
