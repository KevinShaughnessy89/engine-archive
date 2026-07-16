#include "BatchRenderer.hpp"

#include <glm/ext/matrix_float4x4.hpp>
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
#include "rendering/DebugState.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/DisplayState.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/Model.hpp"
#include "rendering/ModelLoader.hpp"
#include "rendering/ShaderProgram.hpp"

void BatchRenderer::init() {
    initializeFramebuffer();
    initializeQuad();
    shadowMapGenerator.init();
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

void BatchRenderer::applyState(RenderLayer layer, const GLStateFlags& required) {
    // DebugState::layerStates always has an entry per layer (eagerly seeded from
    // GLStateFlags::forLayer() at startup), so unless a checkbox in the debug panel's Rendering
    // tab has been touched for this specific layer, `effective` ends up identical to `required`.
    GLStateFlags effective = required;
    const DebugState::LayerDebugState& debug = DebugState::layerStates[layer];
    effective.wireframe = debug.wireframe;
    effective.depthTest = debug.depthTest;
    effective.depthMask = debug.depthMask;
    effective.cullFace = debug.cullFace;
    effective.blend = debug.blend;
    effective.depthClamp = debug.depthClamp;

    GLStateFlags& current = GLState::current;

    if (effective.depthTest != current.depthTest) {
        if (effective.depthTest) {
            glEnable(GL_DEPTH_TEST);
        } else {
            glDisable(GL_DEPTH_TEST);
        }
        current.depthTest = effective.depthTest;
    }
    if (effective.depthFunc != current.depthFunc) {
        glDepthFunc(effective.depthFunc);
        current.depthFunc = effective.depthFunc;
    }
    if (effective.depthMask != current.depthMask) {
        glDepthMask(effective.depthMask ? GL_TRUE : GL_FALSE);
        current.depthMask = effective.depthMask;
    }
    if (effective.cullFace != current.cullFace) {
        if (effective.cullFace) {
            glEnable(GL_CULL_FACE);
        } else {
            glDisable(GL_CULL_FACE);
        }
        current.cullFace = effective.cullFace;
    }
    if (effective.depthClamp != current.depthClamp) {
        if (effective.depthClamp) {
            glEnable(GL_DEPTH_CLAMP);
        } else {
            glDisable(GL_DEPTH_CLAMP);
        }
        current.depthClamp = effective.depthClamp;
    }
    if (effective.blend != current.blend) {
        if (effective.blend) {
            glEnable(GL_BLEND);
        } else {
            glDisable(GL_BLEND);
        }
        current.blend = effective.blend;
    }
    if (effective.blend && (effective.blendSrcFactor != current.blendSrcFactor ||
                            effective.blendDstFactor != current.blendDstFactor)) {
        glBlendFunc(effective.blendSrcFactor, effective.blendDstFactor);
        current.blendSrcFactor = effective.blendSrcFactor;
        current.blendDstFactor = effective.blendDstFactor;
    }
    if (effective.wireframe != current.wireframe) {
        glPolygonMode(GL_FRONT_AND_BACK, effective.wireframe ? GL_LINE : GL_FILL);
        current.wireframe = effective.wireframe;
    }
}

void BatchRenderer::renderBatches(double currentTime) {
    shadowMapGenerator.renderShadowPass(uniformUpdater);

    // applyState() only changes GL state that differs from GLState::current -- it never restores
    // anything after the last entity of a frame, unlike the old handleGLEnable/handleGLDisable
    // brackets. Skybox (last in renderOrder) leaves depthMask=false, and glClear() silently skips
    // the depth buffer whenever GL_DEPTH_WRITEMASK is false, so without this the depth buffer
    // stops clearing from the second frame on -- terrain then depth-tests against stale data from
    // the previous camera angle. renderShadowPass() also raw-toggles GL_CULL_FACE (ending
    // enabled) without updating GLState::current, so that bookkeeping needs resyncing too.
    glDepthMask(GL_TRUE);
    GLState::current.depthMask = true;
    GLState::current.cullFace = true;

    glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
    glViewport(0, 0, windowWidth, windowHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glEnable(GL_DEPTH_TEST);
    // Same desync risk as depthMask/cullFace above: this raw call always forces depth testing on,
    // but without this, GLState::current.depthTest could still read stale from last frame -- if a
    // later layer's required state also happens to be false, applyState would wrongly skip
    // re-disabling it, leaving depth testing silently on where it shouldn't be.
    GLState::current.depthTest = true;
    glEnable(GL_FRAMEBUFFER_SRGB);

    GLuint attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);  // Enable MRT for this draw call

    std::unordered_map<RenderLayer, std::vector<entt::entity>> batches;
    std::unordered_map<RenderLayer, std::vector<entt::entity>> instancedBatches;

    // Repopulated from scratch every frame -- see DebugState::layerRenderStats.
    DebugState::layerRenderStats.clear();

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
        // model's own static geometry
        if (t.layer == RenderLayer::Sun || t.layer == RenderLayer::Skybox) {
            t.shouldRender = true;
        } else if (shouldFrustrumCull(t.model->getMinCoordinates(), t.model->getMaxCoordinates()) ||
                   shouldOccludeCull(t.model->getMaxCoordinates())) {
            t.shouldRender = false;
        } else {
            t.shouldRender = true;
        }
        DebugState::LayerRenderStats& stats = DebugState::layerRenderStats[t.layer];
        stats.submitted++;
        if (t.shouldRender) stats.rendered++;
        batches[t.layer].push_back(entity);
    }

    for (auto instancedEntity : view2) {
        auto t = view2.get<InstancedRenderable>(instancedEntity);
        instancedBatches[t.layer].push_back(instancedEntity);
    }

    for (auto chunkEntity : view3) {
        auto& t = view3.get<ChunkRenderable>(chunkEntity);
        DebugState::LayerRenderStats& stats = DebugState::layerRenderStats[t.layer];
        for (auto& slot : t.model->slots) {
            if (!slot.active) continue;
            slot.shouldRender = !shouldFrustrumCull(slot.aabbMin, slot.aabbMax);
            stats.submitted++;
            if (slot.shouldRender) stats.rendered++;
        }
        batches[t.layer].push_back(chunkEntity);
    }

    for (const auto currentLayer : renderOrder) {
        auto& renderableEntities = batches[currentLayer.layer];
        auto& instancedRenderableEntities = instancedBatches[currentLayer.layer];

        ShaderProgram* shader = useShader(currentLayer.shaderType);

        for (auto entity : renderableEntities) {
            auto [renderable, chunkRenderable] =
                Registry.try_get<Renderable, ChunkRenderable>(entity);
            if (renderable && !renderable->shouldRender) continue;

            TextureState::firstFreeTextureID = 0;
            uniformUpdater.updateUniforms(shader, entity);
            applyState(currentLayer.layer,
                       renderable ? renderable->glStateFlags : chunkRenderable->glStateFlags);

            if (renderable) {
                renderable->model->render(shader, TextureState::firstFreeTextureID);
            } else {
                chunkRenderable->model->render(shader, TextureState::firstFreeTextureID);
            }
        }

        // INSTANCED MODELS

        for (auto renderableEntity : instancedRenderableEntities) {
            if (!Registry.all_of<InstancedRenderable>(renderableEntity)) continue;

            auto& renderData = Registry.get<InstancedRenderable>(renderableEntity);
            if (renderData.shouldRender) {
                TextureState::firstFreeTextureID = 0;

                if (!renderData.model->allInstances.empty()) {
                    cullInstances(renderData, frustumPlanes, visibleInstances);
                    renderData.model->updateVisibleInstances(visibleInstances);

                    DebugState::LayerRenderStats& stats =
                        DebugState::layerRenderStats[currentLayer.layer];
                    stats.submitted += (int)renderData.model->allInstances.size();
                    stats.rendered += (int)visibleInstances.size();
                }

                uniformUpdater.updateUniforms(shader, renderableEntity);

                applyState(currentLayer.layer, renderData.glStateFlags);
                for (auto& mesh : renderData.model->instancedMeshes) {
                    uniformUpdater.updateNormalMapUniform(shader, mesh);
                    mesh.render(shader, TextureState::firstFreeTextureID);
                }
            }
        }
    }

    renderWithBlur();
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
    // Skybox (last thing drawn before this) leaves depthMask=false and depthFunc=GL_LEQUAL on
    // GLState::current, which combine() never diffs against via applyState(). depthMask=false
    // means the depth clear below would silently no-op, and the full-screen quad would then be
    // depth-tested against whatever's left in the default framebuffer's depth buffer -- normally
    // harmless leftover data, but a real window resize (e.g. alt-enter fullscreen) makes the
    // driver reallocate that depth buffer with fresh contents, which can fail GL_LEQUAL and
    // discard the quad entirely, leaving the screen showing just the clear color. The quad
    // doesn't need depth testing at all, so clear properly and disable it outright.
    glDepthMask(GL_TRUE);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glDisable(GL_DEPTH_TEST);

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

    glm::mat4 vp = DisplayState::perspectiveMatrix * viewMatrix;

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

    float tanHalfFovY = std::tan(glm::radians(DisplayState::perspectiveFOV) * 0.5f);
    float nearY = tanHalfFovY * DisplayState::nearPlane;
    float nearX = nearY * DisplayState::aspect;
    float farY = tanHalfFovY * DisplayState::farPlane;
    float farX = farY * DisplayState::aspect;

    std::array<glm::vec3, 8> corners = {
        glm::vec3(-nearX, -nearY, -DisplayState::nearPlane),
        glm::vec3(-nearX, nearY, -DisplayState::nearPlane),
        glm::vec3(nearX, -nearY, -DisplayState::nearPlane),
        glm::vec3(nearX, nearY, -DisplayState::nearPlane),
        glm::vec3(-farX, -farY, -DisplayState::farPlane),
        glm::vec3(-farX, farY, -DisplayState::farPlane),
        glm::vec3(farX, -farY, -DisplayState::farPlane),
        glm::vec3(farX, farY, -DisplayState::farPlane),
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

