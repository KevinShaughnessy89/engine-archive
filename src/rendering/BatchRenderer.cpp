#include "components/rendering/CameraState.hpp"
#include "components/rendering/RenderableUniforms.hpp"
#include "core/PrecompiledHeader.hpp"
// #define ENABLE_LOGGING
#include "BatchRenderer.hpp"
#include "CameraConstants.hpp"
#include "TextureManager.hpp"
#include "common/log.hpp"
#include "components/environment/BiomeState.hpp"
#include "components/environment/WorldBounds.hpp"
#include "components/physics/PhysicsComponents.hpp"
#include "components/rendering/InstancedRenderable.hpp"
#include "components/rendering/Renderable.hpp"
#include "components/rendering/SunState.hpp"
#include "core/Core.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/ChunkManager.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"
#include "sky/SunHelper.hpp"

void BatchRenderer::init() {
    initializeFramebuffer();
    initializeQuad();
}

void BatchRenderer::updateFramebufferWindowSize() {
    glBindTexture(GL_TEXTURE_2D, sceneTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, windowWidth, windowHeight, 0, GL_RGBA, GL_FLOAT,
                 NULL);
    glBindTexture(GL_TEXTURE_2D, brightTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, windowWidth, windowHeight, 0, GL_RGBA, GL_FLOAT,
                 NULL);

    for (int i = 0; i < 2; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
        glBindTexture(GL_TEXTURE_2D, pingpongTex[i]);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, windowWidth, windowHeight, 0, GL_RGBA, GL_FLOAT,
                     nullptr);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
    glBindRenderbuffer(GL_RENDERBUFFER, rbo);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH24_STENCIL8, windowWidth, windowHeight);
}

void debug() {
    float vertices[] = {-0.5f, -0.5f, 0.0f, 0.5f, -0.5f, 0.0f, 0.0f, 0.5f, 0.0f};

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
        std::cout << std::get<int>(value);
    } else if (std::holds_alternative<float>(value)) {
        std::cout << std::get<float>(value);
    } else if (std::holds_alternative<glm::vec2>(value)) {
        glm::vec2 v = std::get<glm::vec2>(value);
        std::cout << v.x << ", " << v.y;
    } else if (std::holds_alternative<glm::vec3>(value)) {
        glm::vec3 v = std::get<glm::vec3>(value);
        std::cout << v.x << ", " << v.y << ", " << v.z;
    } else if (std::holds_alternative<glm::vec4>(value)) {
        glm::vec4 v = std::get<glm::vec4>(value);
        std::cout << v.x << ", " << v.y << ", " << v.z << ", " << v.w;
    } else if (std::holds_alternative<glm::mat3>(value)) {
        glm::mat3 m = std::get<glm::mat3>(value);
        for (int row = 0; row < 3; ++row) {
            for (int col = 0; col < 3; ++col) {
                std::cout << m[col][row];
                if (col < 2) std::cout << ", ";
            }
            if (row < 2) std::cout << " | ";
        }
    } else if (std::holds_alternative<glm::mat4>(value)) {
        glm::mat4 m = std::get<glm::mat4>(value);
        for (int row = 0; row < 4; ++row) {
            for (int col = 0; col < 4; ++col) {
                std::cout << m[col][row];
                if (col < 3) std::cout << ", ";
            }
            if (row < 3) std::cout << " | ";
        }
    } else {
        std::cout << "Unknown type";
    }

    std::cout << std::endl;
}

void BatchRenderer::updateGlobalUniforms() {
    auto& cam = Registry.get<CameraState>(Registry.view<CameraState>().front());
    auto& sun = Registry.get<SunState>(Registry.view<SunState>().front());
    auto& world = Registry.get<WorldBounds>(Registry.view<WorldBounds>().front());
    auto& biome = Registry.get<BiomeState>(Registry.view<BiomeState>().front());

    for (auto& u : globalUniforms) {
        if (u.name == "viewPos") {
            u.value = cam.cameraPosition;
        } else if (u.name == "view") {
            u.value = glm::lookAtRH(cam.cameraPosition, cam.cameraPosition + cam.cameraForward,
                                    CameraConstants::WORLD_UP_AXIS);
        } else if (u.name == "projection") {
            u.value = Display.getPerspectiveMatrix();
        } else if (u.name == "sunPosition") {
            u.value = sun.position;
        } else if (u.name == "worldMin") {
            u.value = world.worldMin;
        } else if (u.name == "worldMax") {
            u.value = world.worldMax;
        } else if (u.name == "globalMinHeight") {
            u.value = world.globalMinHeight;
        } else if (u.name == "globalMaxHeight") {
            u.value = world.globalMaxHeight;
        } else if (u.name == "biomeType") {
            u.value = biome.biomeType;
        }
    }
}

glm::mat4 calculateModelMatrix(entt::entity e) {
    auto& position = Registry.get<Position>(e).value;
    auto& orientation = Registry.get<Orientation>(e);
    glm::mat4 T = glm::translate(glm::mat4(1.0f), position);
    glm::mat4 R = glm::mat4(orientation.rotationMatrix);
    return T * R;
}

void BatchRenderer::renderBatches(double currentTime) {
    glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
    glViewport(0, 0, windowWidth, windowHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);

    GLuint attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);  // Enable MRT for this draw call

    std::unordered_map<RenderLayer, std::vector<entt::entity>> batches;

    auto view = Registry.view<Renderable>();

    for (auto entity : view) {
        auto t = view.get<Renderable>(entity);
        batches[t.layer].push_back(entity);
    }

    for (const auto currentLayer : renderOrder) {
        auto& renderableEntities = batches[currentLayer];

        ShaderProgram* shader = Display.getShaderProgramFromID(
            Registry.get<Renderable>(renderableEntities.front()).shaderID);

        shader->use();

        // GLOBAL UNIFORMS
        updateGlobalUniforms();
        for (auto& uniform : globalUniforms) {
            updateUniform(uniform, shader);
        }

        // GLOBAL TEXTURES
        firstFreeTextureID = 0;
        for (const auto& texture : Textures.globalTextureUniforms) {
            updateTextureUniform(texture, shader);
        }

        // MODELS
        for (auto entity : renderableEntities) {
            auto renderableData = Registry.get<Renderable>(entity);
            if (!renderableData.shouldRender) continue;
            switch (currentLayer) {
                case RenderLayer::Sun: {
                    SunState& sunState = Registry.get<SunState>(entity);
                    if (sunState.position.y < -SunHelper::radius) continue;

                    SunHelper::updateSunPosition(sunState.position, sunState.colour);
                    glm::mat4 model = calculateModelMatrix(entity);

                    // std::cout << "sunPosition: (" << sunPosition.x << ", " << sunPosition.y << ",
                    // " << sunPosition.z << ")" << std::endl;
                    updateUniform(UniformData("sunPosition", sunState.position), shader);
                    updateUniform(UniformData("sunColour", sunState.colour), shader);
                    updateUniform(UniformData("intensity", 1.0f), shader);

                    float time = SunHelper::calculateTimeOfDay();
                    updateUniform(UniformData("time", time), shader);

                    break;
                }
                case RenderLayer::Terrain: {
                    glm::mat4 modelMatrix = calculateModelMatrix(entity);
                    updateUniform(UniformData("model", modelMatrix), shader);

                    float maxHeight = Chunks.getGlobalMaxHeight();
                    float minHeight = Chunks.getGlobalMinHeight();

                    updateUniform(UniformData("globalMinHeight", modelMatrix), shader);
                    updateUniform(UniformData("globalMaxHeight", modelMatrix), shader);

                    glm::vec2 worldMin = Chunks.getWorldMin();
                    glm::vec2 worldMax = Chunks.getWorldMax();

                    updateUniform(UniformData("worldMin", worldMin), shader);
                    updateUniform(UniformData("worldMax", worldMax), shader);

                    break;
                }
                default: {
                    case RenderLayer::Skybox: {
                        glm::mat4 modelMatrix = calculateModelMatrix(entity);
                        updateUniform(UniformData("model", modelMatrix), shader);
                        break;
                    }
                }
            }

            if (currentLayer == RenderLayer::Skybox) {
                glDepthFunc(GL_LEQUAL);
                glDisable(GL_CULL_FACE);
                renderableData.model->render(shader, this->firstFreeTextureID);
                glEnable(GL_CULL_FACE);
                glDepthFunc(GL_LESS);
            }
            if (currentLayer == RenderLayer::Sun) {
                glDepthMask(GL_FALSE);
                glEnable(GL_DEPTH_TEST);
                glDisable(GL_CULL_FACE);
                renderableData.model->render(shader, this->firstFreeTextureID);
                glEnable(GL_CULL_FACE);  // Restore if you use it elsewhere
                glDepthMask(GL_TRUE);
            } else
                renderableData.model->render(shader, this->firstFreeTextureID);
        }

        // INSTANCED MODELS

        auto instancedModels = Registry.view<InstancedRenderable>();

        for (auto renderable : instancedModels) {
            auto& e = Registry.get<InstancedRenderable>(renderable);
            auto renderableUniforms = Registry.try_get<RenderableUniforms>(renderable);

            // update per-renderable uniforms (same as normal models)
            if (renderableUniforms && !renderableUniforms->uniforms.empty()) {
                for (auto& uniform : renderableUniforms->uniforms) {
                    updateUniform(uniform, shader);
                }
            }

            // render
            if (e.shouldRender) {
                e.model->render(shader, this->firstFreeTextureID);
            }
        }
    }

    // glDisable(GL_BLEND);
    renderWithBlur();
    // glEnable(GL_BLEND);
}

void BatchRenderer::updateUniform(const UniformData& uniform, ShaderProgram* shader) {
    // printVariant(uniform.name, uniform.value);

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

void BatchRenderer::updateTextureUniform(const TextureUniformData uniform, ShaderProgram* shader) {
    // std::cout << "Updating texture uniform: " << uniform.name << std::endl;
    // std::cout << "Texture ID: " << this->textureId << std::endl;
    // std::cout << "Texture value: " << uniform.value << std::endl;
    // std::cout << "Shader ID: " << shader->ID << std::endl;

    glActiveTexture(GL_TEXTURE0 + this->firstFreeTextureID);
    glBindTexture(GL_TEXTURE_2D, uniform.value);
    shader->setInt(uniform.name, this->firstFreeTextureID);
    this->firstFreeTextureID++;

    GLenum err = glGetError();
    if (err != GL_NO_ERROR) {
        std::cout << "OpenGL Error: " << err << std::endl;
    }
}

void BatchRenderer::initializeQuad() {
    float quadVertices[] = {
        // positions   // texCoords
        -1.0f, 1.0f, 0.0f, 1.0f, -1.0f, -1.0f, 0.0f, 0.0f, 1.0f, -1.0f, 1.0f, 0.0f,

        -1.0f, 1.0f, 0.0f, 1.0f, 1.0f,  -1.0f, 1.0f, 0.0f, 1.0f, 1.0f,  1.0f, 1.0f};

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

    glBindVertexArray(0);  // Unbind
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
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, windowWidth, windowHeight, 0, GL_RGBA, GL_FLOAT,
                 NULL);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex, 0);

    glGenTextures(1, &brightTex);
    glBindTexture(GL_TEXTURE_2D, brightTex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, windowWidth, windowHeight, 0, GL_RGBA, GL_FLOAT,
                 nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, brightTex, 0);

    GLuint attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);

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
    std::string statusString;

    switch (status) {
        case GL_FRAMEBUFFER_COMPLETE:
            statusString = "GL_FRAMEBUFFER_COMPLETE";
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT:
            statusString = "GL_FRAMEBUFFER_INCOMPLETE_ATTACHMENT";
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT:
            statusString = "GL_FRAMEBUFFER_INCOMPLETE_MISSING_ATTACHMENT";
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER:
            statusString = "GL_FRAMEBUFFER_INCOMPLETE_DRAW_BUFFER";
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER:
            statusString = "GL_FRAMEBUFFER_INCOMPLETE_READ_BUFFER";
            break;
        case GL_FRAMEBUFFER_UNSUPPORTED:
            statusString = "GL_FRAMEBUFFER_UNSUPPORTED";
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE:
            statusString = "GL_FRAMEBUFFER_INCOMPLETE_MULTISAMPLE";
            break;
        case GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS:
            statusString = "GL_FRAMEBUFFER_INCOMPLETE_LAYER_TARGETS";
            break;
        default:
            statusString = "UNKNOWN_STATUS";
            break;
    }

    glGenFramebuffers(2, pingpongFBO);
    glGenTextures(2, pingpongTex);
    for (int i = 0; i < 2; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[i]);
        glBindTexture(GL_TEXTURE_2D, pingpongTex[i]);
        glDrawBuffer(GL_COLOR_ATTACHMENT0);
        glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, windowWidth, windowHeight, 0, GL_RGBA, GL_FLOAT,
                     nullptr);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
        glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
        glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, pingpongTex[i],
                               0);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}

void BatchRenderer::renderWithBlur() {
    blur();
    combine();
}

void BatchRenderer::blur() {
    ShaderProgram* blurShader = Display.getBlurShader();

    blurShader->use();

    bool firstIteration = true;
    int blurPasses = 10;
    horizontal = false;

    for (int i = 0; i < blurPasses; ++i) {
        glBindFramebuffer(GL_FRAMEBUFFER, pingpongFBO[horizontal]);
        glViewport(0, 0, windowWidth, windowHeight);
        glClear(GL_COLOR_BUFFER_BIT);
        blurShader->setBool("horizontal", horizontal);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, firstIteration ? brightTex : pingpongTex[!horizontal]);
        blurShader->setInt("image", 0);
        drawQuad();  // draws with current shader and texture

        horizontal = !horizontal;
        if (firstIteration) firstIteration = false;
    }
}

void BatchRenderer::combine() {
    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    ShaderProgram* combineShader = Display.getCombineShader();
    combineShader->use();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, sceneTex);  // original scene
    combineShader->setInt("sceneTex", 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, pingpongTex[!horizontal]);  // final blurred bloom
    combineShader->setInt("bloomBlur", 1);

    drawQuad();
}