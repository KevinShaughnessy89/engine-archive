#include "BatchRenderer.hpp"

#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/matrix_access.hpp>

#include "CameraConstants.hpp"
#include "CameraController.hpp"
#include "TextureState.hpp"
#include "components/rendering/CameraState.hpp"
#include "components/rendering/ChunkRenderable.hpp"
#include "components/rendering/InstancedRenderable.hpp"
#include "components/rendering/Renderable.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "environment/EnvironmentState.hpp"
#include "rendering/ChunkModel.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/ShadowState.hpp"
#include "rendering/sky/SunHelper.hpp"

void BatchRenderer::init() {
    initializeFramebuffer();
    initializeQuad();
    initializeShadowMap();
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

ShaderProgram* BatchRenderer::useShader(ShaderType shaderType) {
    ShaderProgram* shader = Display.getShaderProgramFromType(shaderType);
    shader->use();
    return shader;
}

void BatchRenderer::cullInstances(InstancedRenderable& renderable,
                                  const std::array<glm::vec4, 6>& frustumPlanes,
                                  std::vector<InstancedMeshVertex>& visibleInstances) {
    visibleInstances.clear();

    // A bounding sphere centered on the instance's own placement point is rotation-invariant
    // (instancedModelShader.vert only yaws the mesh around that point), so one radius computed
    // from the model's local-space AABB covers every instance regardless of its rotation.
    glm::vec3 localMin = renderable.model->getMinCoordinates();
    glm::vec3 localMax = renderable.model->getMaxCoordinates();
    glm::vec3 localExtent(std::max(std::abs(localMin.x), std::abs(localMax.x)),
                          std::max(std::abs(localMin.y), std::abs(localMax.y)),
                          std::max(std::abs(localMin.z), std::abs(localMax.z)));
    float localRadius = glm::length(localExtent);

    for (const auto& instance : renderable.model->allInstances) {
        float worldRadius = localRadius * instance.size.x;

        bool outside = false;
        for (const auto& plane : frustumPlanes) {
            float distance = glm::dot(glm::vec3(plane), instance.position) + plane.w;
            if (distance < -worldRadius) {
                outside = true;
                break;
            }
        }

        if (!outside) visibleInstances.push_back(instance);
    }
}

void BatchRenderer::renderBatches(double currentTime) {
    renderShadowPass();

    glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
    glViewport(0, 0, windowWidth, windowHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    glEnable(GL_FRAMEBUFFER_SRGB);

    GLuint attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);  // Enable MRT for this draw call

    std::unordered_map<RenderLayer, std::vector<entt::entity>> batches;
    std::unordered_map<RenderLayer, std::vector<entt::entity>> instancedBatches;
    std::unordered_map<RenderLayer, std::vector<entt::entity>> chunkBatches;

    // Computed once and reused for every instance below -- shouldFrustrumCull() recomputes this
    // internally per call, which is fine for the handful of per-entity Renderable/chunk checks
    // below but would mean redoing the same view/projection work per tree instance.
    std::array<glm::vec4, 6> frustumPlanes = getFrustrumPlanes();
    std::vector<InstancedMeshVertex> visibleInstances;

    auto view1 = Registry.view<Renderable>();
    auto view2 = Registry.view<InstancedRenderable>();
    auto view3 = Registry.view<ChunkRenderable>();

    for (auto entity : view1) {
        auto& t = view1.get<Renderable>(entity);
        // Sun/Skybox are positioned via a dynamic transform in UniformUpdater rather than the
        // model's own static geometry, so their local-space AABB (computed once at load, centered
        // near the mesh's own origin) doesn't reflect where they actually render -- same reason
        // renderShadowPass() already skips them. Cull-testing that stale local box against the
        // frustum was rejecting the sun almost anytime the camera wasn't near world-origin.
        if (t.layer == RenderLayer::Sun || t.layer == RenderLayer::Skybox) {
            t.shouldRender = true;
        } else if (shouldFrustrumCull(t.model->getMinCoordinates(), t.model->getMaxCoordinates()) ||
                   shouldOccludeCull(t.model->getMaxCoordinates())) {
            t.shouldRender = false;
        } else {
            t.shouldRender = true;
        }
        batches[t.layer].push_back(entity);
    }

    for (auto instancedEntity : view2) {
        auto t = view2.get<InstancedRenderable>(instancedEntity);
        instancedBatches[t.layer].push_back(instancedEntity);
    }

    for (auto chunkEntity : view3) {
        auto& t = view3.get<ChunkRenderable>(chunkEntity);
        for (auto& slot : t.model->slots) {
            if (!slot.active) continue;
            // shouldOccludeCull() disabled: a single straight-line height sample to
            // slot.aabbMax is unreliable at low camera height (grazing-angle false positives
            // cull nearby terrain). Revisit with a proper occlusion technique later.
            slot.shouldRender = !shouldFrustrumCull(slot.aabbMin, slot.aabbMax);
            // slot.shouldRender = !(shouldFrustrumCull(slot.aabbMin, slot.aabbMax) ||
            //                       shouldOccludeCull(slot.aabbMax));
        }
        chunkBatches[t.layer].push_back(chunkEntity);
    }

    for (const auto currentLayer : renderOrder) {
        auto& renderableEntities = batches[currentLayer.layer];
        auto& instancedRenderableEntities = instancedBatches[currentLayer.layer];

        ShaderProgram* shader = useShader(currentLayer.shaderType);

        // GLOBAL UNIFORMS
        uniformUpdater.updateGlobalUniforms(shader);

        // MODELS
        for (auto entity : renderableEntities) {
            if (!Registry.all_of<Renderable>(entity)) continue;
            auto renderableData = Registry.get<Renderable>(entity);
            if (!renderableData.shouldRender) continue;
            TextureState::firstFreeTextureID = 0;

            uniformUpdater.updateUniforms(renderableData, entity);

            switch (currentLayer.layer) {
                case RenderLayer::Skybox:
                    glDepthFunc(GL_LEQUAL);
                    glDepthMask(GL_FALSE);
                    glDisable(GL_CULL_FACE);
                    renderableData.model->render(shader, TextureState::firstFreeTextureID);
                    glEnable(GL_CULL_FACE);
                    glDepthMask(GL_TRUE);
                    glDepthFunc(GL_LESS);
                    break;

                case RenderLayer::Sun:
                    glDepthMask(GL_FALSE);
                    glEnable(GL_DEPTH_TEST);
                    glDisable(GL_CULL_FACE);
                    // The sun's orbit (SunHelper::distance/h) can exceed farPlane (e.g. ~1131
                    // units at zenith vs. a 1000-unit far plane), which the hardware would
                    // otherwise clip entirely -- most noticeable when the sun sits dead-center
                    // in view (highest in the sky). Clamp instead of clip so it still draws,
                    // pinned at max depth, without touching the global far plane tuning.
                    glEnable(GL_DEPTH_CLAMP);
                    renderableData.model->render(shader, TextureState::firstFreeTextureID);
                    glDisable(GL_DEPTH_CLAMP);
                    glEnable(GL_CULL_FACE);
                    glDepthMask(GL_TRUE);
                    break;
                case RenderLayer::Terrain:
                default:
                    renderableData.model->render(shader, TextureState::firstFreeTextureID);
                    break;
            }
        }

        // INSTANCED MODELS

        auto& instancedRenderableEntitiees = instancedBatches[currentLayer.layer];

        for (auto renderableEntity : instancedRenderableEntitiees) {
            if (!Registry.all_of<InstancedRenderable>(renderableEntity)) continue;

            auto& renderData = Registry.get<InstancedRenderable>(renderableEntity);
            if (renderData.shouldRender) {
                TextureState::firstFreeTextureID = 0;

                // Models with a full placement list (currently just trees) get frustum-culled
                // per instance before upload; models fed directly every frame (weather particles,
                // which never populate allInstances) render whatever their buffer already holds.
                if (!renderData.model->allInstances.empty()) {
                    cullInstances(renderData, frustumPlanes, visibleInstances);
                    renderData.model->updateVisibleInstances(visibleInstances);
                }

                switch (renderData.layer) {
                    case RenderLayer::Weather: {
                        glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                        for (auto& mesh : renderData.model->instancedMeshes) {
                            uniformUpdater.updateUniforms(renderData, renderableEntity, mesh);
                            mesh.render(shader, TextureState::firstFreeTextureID);
                        }
                        glDisable(GL_BLEND);
                        glDisable(GL_PROGRAM_POINT_SIZE);
                        break;
                    }
                    default: {
                        for (auto& mesh : renderData.model->instancedMeshes) {
                            uniformUpdater.updateUniforms(renderData, renderableEntity, mesh);
                            mesh.render(shader, TextureState::firstFreeTextureID);
                        }
                    }
                }
            }
        }

        if (currentLayer.layer == RenderLayer::Terrain) {
            for (auto chunkEntity : chunkBatches[currentLayer.layer]) {
                if (!Registry.all_of<ChunkRenderable>(chunkEntity)) continue;

                auto& renderData = Registry.get<ChunkRenderable>(chunkEntity);
                uniformUpdater.updateUniforms(renderData);
                renderData.model->render(shader, TextureState::firstFreeTextureID);
            }
        }
    }

    // render

    // glDisable(GL_BLEND);
    renderWithBlur();
    // glEnable(GL_BLEND);
    glDisable(GL_FRAMEBUFFER_SRGB);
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
bool BatchRenderer::shouldFrustrumCull(const glm::vec3& min, const glm::vec3& max) {
    auto planes = getFrustrumPlanes();

    for (const auto& plane : planes) {
        if (aabbOutsidePlane(plane, min, max)) {
            return true;  // Cull this model
        }
    }
    return false;
}

std::array<glm::vec4, 6> BatchRenderer::getFrustrumPlanes() {
    CameraState& cam = CameraController::getCameraState(CameraController::activeCamera);

    glm::mat4 viewMatrix = glm::lookAtRH(cam.cameraPosition, cam.cameraPosition + cam.cameraForward,
                                         CameraConstants::WORLD_UP_AXIS);

    glm::mat4 vp = Display.getPerspectiveMatrix() * viewMatrix;

    std::array<glm::vec4, 6> planes;

    planes[0] = glm::row(vp, 3) + glm::row(vp, 0);  // Left
    planes[1] = glm::row(vp, 3) - glm::row(vp, 0);  // Right
    planes[2] = glm::row(vp, 3) + glm::row(vp, 1);  // Bottom
    planes[3] = glm::row(vp, 3) - glm::row(vp, 1);  // Top
    planes[4] = glm::row(vp, 3) + glm::row(vp, 2);  // Near
    planes[5] = glm::row(vp, 3) - glm::row(vp, 2);  // Far

    for (auto& p : planes) {
        float len = glm::length(glm::vec3(p));
        p /= len;
    }
    return planes;
}

std::array<glm::vec3, 8> BatchRenderer::getFrustumCornersWorldSpace() {
    CameraState& cam = CameraController::getCameraState(CameraController::activeCamera);

    glm::mat4 viewMatrix = glm::lookAtRH(cam.cameraPosition, cam.cameraPosition + cam.cameraForward,
                                         CameraConstants::WORLD_UP_AXIS);

    // Build corners from the projection's near/far tangent extents and rotate them into world
    // space via inverse(view) alone, rather than inverting the full view-projection matrix.
    // With nearPlane=0.1/farPlane=1000 the projection matrix is poorly conditioned (10000:1
    // depth ratio), so inverting view-projection every frame recovered corners that jittered by
    // a fraction of a unit from float rounding, moving the frustum's bounding radius depending on
    // camera orientation even though the frustum's shape (and true radius) never changes under a
    // pure rotation. inverse(view) is a rigid transform (condition number 1), so this is exact.
    glm::mat4 invView = glm::inverse(viewMatrix);

    float tanHalfFovY = std::tan(glm::radians(Display.perspectiveFOV) * 0.5f);
    float nearY = tanHalfFovY * Display.nearPlane;
    float nearX = nearY * Display.aspect;
    float farY = tanHalfFovY * Display.farPlane;
    float farX = farY * Display.aspect;

    std::array<glm::vec3, 8> corners = {
        glm::vec3(-nearX, -nearY, -Display.nearPlane), glm::vec3(-nearX, nearY, -Display.nearPlane),
        glm::vec3(nearX, -nearY, -Display.nearPlane),  glm::vec3(nearX, nearY, -Display.nearPlane),
        glm::vec3(-farX, -farY, -Display.farPlane),    glm::vec3(-farX, farY, -Display.farPlane),
        glm::vec3(farX, -farY, -Display.farPlane),     glm::vec3(farX, farY, -Display.farPlane),
    };

    for (auto& c : corners) c = glm::vec3(invView * glm::vec4(c, 1.0f));
    return corners;
}

bool BatchRenderer::aabbOutsidePlane(const glm::vec4& plane, const glm::vec3& min,
                                     const glm::vec3& max) {
    glm::vec3 positiveVertex = min;
    if (plane.x >= 0) positiveVertex.x = max.x;
    if (plane.y >= 0) positiveVertex.y = max.y;
    if (plane.z >= 0) positiveVertex.z = max.z;

    float distance = plane.x * positiveVertex.x + plane.y * positiveVertex.y +
                     plane.z * positiveVertex.z + plane.w;
    return distance < 0;  // fully behind (outside) this plane
}

bool BatchRenderer::shouldOccludeCull(const glm::vec3& targetPoint) {
    CameraState& cam = CameraController::getCameraState(CameraController::activeCamera);
    glm::vec3 cameraPosition = cam.cameraPosition;
    int numSamples = 8;
    glm::vec3 toChunk = targetPoint - cameraPosition;

    for (int i = 1; i < numSamples; i++) {
        float t = static_cast<float>(i) / numSamples;
        glm::vec3 samplePos = cameraPosition + toChunk * t;
        float terrainHeight = heightMapGenerator.getHeightAt(samplePos.x, samplePos.z);

        if (terrainHeight > samplePos.y) {
            return true;
        }
    }
    return false;
}

void BatchRenderer::initializeShadowMap() {
    glGenFramebuffers(1, &shadowMapFBO);

    glGenTextures(1, &shadowMapTexture);
    glBindTexture(GL_TEXTURE_2D, shadowMapTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT, shadowMapSize, shadowMapSize, 0,
                 GL_DEPTH_COMPONENT, GL_FLOAT, nullptr);

    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_BORDER);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_BORDER);
    // Outside the shadow map's covered area reads as max depth, i.e. "not in shadow", rather
    // than wrapping/repeating whatever happens to be at the opposite edge.
    float borderColor[] = {1.0f, 1.0f, 1.0f, 1.0f};
    glTexParameterfv(GL_TEXTURE_2D, GL_TEXTURE_BORDER_COLOR, borderColor);

    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, shadowMapTexture, 0);
    glDrawBuffer(GL_NONE);
    glReadBuffer(GL_NONE);

    GLenum status = glCheckFramebufferStatus(GL_FRAMEBUFFER);
    if (status != GL_FRAMEBUFFER_COMPLETE) {
        std::cout << "Shadow map framebuffer incomplete: " << std::hex << status << std::endl;
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    ShadowState::shadowMapTexture = shadowMapTexture;
}

glm::mat4 BatchRenderer::computeLightSpaceMatrix() {
    std::array<glm::vec3, 8> corners = getFrustumCornersWorldSpace();

    glm::vec3 center(0.f);
    for (auto c : corners) center += c;
    center /= 8;

    float radius = 0;
    for (auto c : corners) radius = std::max(radius, glm::length(c - center));

    float shadowOrthoHalfExtent = radius;

    float worldUnitsPerTexel = (2 * shadowOrthoHalfExtent) / shadowMapSize;

    glm::vec3 sunPosition = glm::vec3(0.7f, 0.09f, 0.4f);
    glm::vec3 sunColour;
    // SunHelper::updateSunPosition(sunPosition, sunColour);
    glm::vec3 lightDir = glm::normalize(sunPosition);

    CameraState& cam = CameraController::getCameraState(CameraController::activeCamera);

    glm::vec3 sceneCenter = center;

    // Push the light eye back by (at least) the frustum's bounding-sphere radius, not a fixed
    // constant -- radius grows with farPlane/FOV and regularly exceeds a fixed push-back
    // distance, which put the eye inside the bounding sphere. Depending on which absolute
    // direction the camera faced relative to the fixed sun direction, that clipped either the
    // near or far corners of the frustum out of the shadow map (looked like shadows vanishing
    // when panning one way but not the other).
    float lightDistance = radius + 10.0f;

    glm::vec3 eye = lightDir * lightDistance;

    // use a fixed-space reference matrix for lightView
    glm::mat4 lightView = glm::lookAt(eye, glm::vec3(0.f), CameraConstants::WORLD_UP_AXIS);

    glm::vec4 lightSpaceSceneCenter = lightView * glm::vec4(sceneCenter, 1.f);

    lightSpaceSceneCenter.x =
        std::floor(lightSpaceSceneCenter.x / worldUnitsPerTexel) * worldUnitsPerTexel;
    lightSpaceSceneCenter.y =
        std::floor(lightSpaceSceneCenter.y / worldUnitsPerTexel) * worldUnitsPerTexel;

    glm::vec4 snappedToGridSceneCenter = glm::inverse(lightView) * lightSpaceSceneCenter;

    glm::mat4 lightViewSnapped =
        glm::lookAt(glm::vec3(snappedToGridSceneCenter) + lightDir * lightDistance,
                    glm::vec3(snappedToGridSceneCenter), CameraConstants::WORLD_UP_AXIS);

    // eye sits `lightDistance` from center, and every corner is within `radius` of center, so
    // the closest/farthest a corner can be from eye is lightDistance -/+ radius -- symmetric
    // regardless of camera facing direction.
    float shadowNearPlaneDynamic = std::max(0.1f, lightDistance - radius);
    float shadowFarPlaneDynamic = lightDistance + radius + 10.0f;  // margin for safety

    glm::mat4 lightProjection =
        glm::ortho(-shadowOrthoHalfExtent, shadowOrthoHalfExtent, -shadowOrthoHalfExtent,
                   shadowOrthoHalfExtent, shadowNearPlaneDynamic, shadowFarPlaneDynamic);

    return lightProjection * lightViewSnapped;
}

void BatchRenderer::renderShadowPass() {
    ShadowState::lightSpaceMatrix = computeLightSpaceMatrix();

    ShaderProgram* shadowShader = Display.getShadowDepthShader();

    glViewport(0, 0, shadowMapSize, shadowMapSize);
    glBindFramebuffer(GL_FRAMEBUFFER, shadowMapFBO);
    glClear(GL_DEPTH_BUFFER_BIT);

    shadowShader->use();
    shadowShader->setMat4("lightSpaceMatrix", ShadowState::lightSpaceMatrix);

    auto chunkView = Registry.view<ChunkRenderable>();
    for (auto entity : chunkView) {
        auto& renderable = chunkView.get<ChunkRenderable>(entity);
        shadowShader->setMat4("model", glm::mat4(1.0f));
        renderable.model->render(shadowShader, 0, /*ignoreCulling=*/true);
    }

    auto renderableView = Registry.view<Renderable>();
    for (auto entity : renderableView) {
        auto& renderable = renderableView.get<Renderable>(entity);
        if (renderable.layer == RenderLayer::Skybox || renderable.layer == RenderLayer::Sun)
            continue;

        shadowShader->setMat4("model", uniformUpdater.calculateModelMatrix(entity));
        renderable.model->render(shadowShader, 0);
    }

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
    glViewport(0, 0, windowWidth, windowHeight);
}