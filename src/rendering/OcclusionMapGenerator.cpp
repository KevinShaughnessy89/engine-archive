#include "OcclusionMapGenerator.hpp"

#include <random>

#include "DisplayState.hpp"
#include "components/rendering/ChunkRenderable.hpp"
#include "components/rendering/Renderable.hpp"
#include "core/Core.hpp"
#include "core/PrecompiledHeader.hpp"
#include "entt-main/src/entt/entt.hpp"
#include "rendering/ChunkModel.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/GLState.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/Model.hpp"
#include "rendering/ShaderProgram.hpp"
#include "rendering/UniformUpdater.hpp"

void OcclusionMapGenerator::init() {
    // --- G-buffer: position + normal prepass ---
    glGenFramebuffers(1, &gBufferFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, gBufferFBO);

    glGenTextures(1, &gPositionTexture);
    glBindTexture(GL_TEXTURE_2D, gPositionTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, DisplayState::screenWidth,
                 DisplayState::screenHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gPositionTexture,
                           0);

    glGenTextures(1, &gNormalTexture);
    glBindTexture(GL_TEXTURE_2D, gNormalTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, DisplayState::screenWidth,
                 DisplayState::screenHeight, 0, GL_RGBA, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT1, GL_TEXTURE_2D, gNormalTexture, 0);

    GLuint attachments[2] = {GL_COLOR_ATTACHMENT0, GL_COLOR_ATTACHMENT1};
    glDrawBuffers(2, attachments);

    glGenRenderbuffers(1, &gBufferDepthRBO);
    glBindRenderbuffer(GL_RENDERBUFFER, gBufferDepthRBO);
    glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT, DisplayState::screenWidth,
                          DisplayState::screenHeight);
    glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER,
                              gBufferDepthRBO);

    // --- Raw (pre-blur) SSAO output ---
    glGenFramebuffers(1, &ssaoRawFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoRawFBO);

    glGenTextures(1, &ssaoRawTexture);
    glBindTexture(GL_TEXTURE_2D, ssaoRawTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, DisplayState::screenWidth, DisplayState::screenHeight, 0,
                 GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoRawTexture, 0);

    // --- Blurred (final) SSAO output --- THIS WAS MISSING
    glGenFramebuffers(1, &ssaoBlurFBO);
    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);

    glGenTextures(1, &ssaoBlurTexture);
    glBindTexture(GL_TEXTURE_2D, ssaoBlurTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RED, DisplayState::screenWidth, DisplayState::screenHeight, 0,
                 GL_RED, GL_FLOAT, nullptr);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, ssaoBlurTexture, 0);

    glBindFramebuffer(GL_FRAMEBUFFER, 0);

    generateKernel();

    gShader = new ShaderProgram(Config::gBufferVertexPath, Config::gBufferFragmentPath);
    gBufferInstancedShader =
        new ShaderProgram(Config::gBufferInstancedVertexPath, Config::gBufferFragmentPath);
    ssaoShader = new ShaderProgram(Config::ssaoVertexPath, Config::ssaoFragmentPath);
    blurShader = new ShaderProgram(Config::ssaoBlurVertexPath, Config::ssaoBlurFragmentPath);
}

void OcclusionMapGenerator::generateKernel() {
    std::uniform_real_distribution<float> randomFloats(0.0, 1.0);
    std::default_random_engine generator;  // has no seed, will produce identical results each time

    for (unsigned int i = 0; i < 32; i++) {
        glm::vec3 sample(randomFloats(generator) * 2.0f - 1.0f,
                         randomFloats(generator) * 2.0f - 1.0f, randomFloats(generator));
        sample = glm::normalize(sample);
        sample *= randomFloats(generator);

        // ease in curve, use for LOD
        float scale = float(i) / 32.0f;
        scale = glm::mix(0.1f, 1.0f, scale * scale);
        sample *= scale;

        sampleKernel.push_back(sample);
    }

    std::vector<glm::vec3> sampleNoise;
    for (unsigned int i = 0; i < 16; i++) {
        glm::vec3 noise(randomFloats(generator) * 2.0f - 1.0f,
                        randomFloats(generator) * 2.0f - 1.0f, 0.0f);
        sampleNoise.push_back(noise);
    }

    glGenTextures(1, &noiseTexture);
    glBindTexture(GL_TEXTURE_2D, noiseTexture);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA16F, 4, 4, 0, GL_RGB, GL_FLOAT, &sampleNoise[0]);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
}

void OcclusionMapGenerator::generateOcclusionMap() {
    glBindFramebuffer(GL_FRAMEBUFFER, gBufferFBO);
    glViewport(0, 0, DisplayState::screenWidth, DisplayState::screenHeight);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    GLStateFlags flags;
    flags.depthTest = true;
    flags.cullFace = false;
    GLState::applyState(flags);

    gShader->use();

    auto chunkView = Registry.view<ChunkRenderable>();
    for (auto entity : chunkView) {
        auto& renderable = chunkView.get<ChunkRenderable>(entity);
        UniformUpdater::updateUniforms(gShader, entity);
        renderable.model->render(gShader, 0, /*ignoreCulling=*/true,
                                 /*bindTextures=*/false);
    }

    auto renderableView = Registry.view<Renderable>();
    for (auto entity : renderableView) {
        auto& renderable = renderableView.get<Renderable>(entity);
        UniformUpdater::updateUniforms(gShader, entity);
        if (renderable.layer == RenderLayer::Skybox || renderable.layer == RenderLayer::Sun)
            continue;
        renderable.model->render(gShader, 0, /*bindTextures=*/false);
    }

    gBufferInstancedShader->use();

    auto instancedView = Registry.view<InstancedRenderable>();
    for (auto entity : instancedView) {
        auto& renderable = instancedView.get<InstancedRenderable>(entity);
        UniformUpdater::updateUniforms(gBufferInstancedShader, entity);
        if (renderable.layer == RenderLayer::Weather) continue;

        for (auto& mesh : renderable.model->instancedMeshes) {
            mesh.render(gBufferInstancedShader, 0, /*bindTextures=*/false);
        }
    }

    GLStateFlags state;
    state.depthTest = false;
    GLState::applyState(state);

    glBindFramebuffer(GL_FRAMEBUFFER, ssaoRawFBO);
    glClear(GL_COLOR_BUFFER_BIT);
    ssaoShader->use();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, gPositionTexture);
    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, gNormalTexture);
    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, noiseTexture);
    glActiveTexture(GL_TEXTURE3);

    for (int i = 0; i < sampleKernel.size(); i++) {
        ssaoShader->setVec3("samples[" + std::to_string(i) + "]", sampleKernel[i]);
    }

    ssaoShader->setMat4("projection", DisplayState::perspectiveMatrix);
    UniformUpdater::updateUniform(UniformData(UniformName::ScreenWidth, DisplayState::screenWidth),
                                  ssaoShader);
    UniformUpdater::updateUniform(
        UniformData(UniformName::ScreenHeight, DisplayState::screenHeight), ssaoShader);

    Display.getRenderer().drawQuad();

    glBindFramebuffer(GL_FRAMEBUFFER, ssaoBlurFBO);
    glClear(GL_COLOR_BUFFER_BIT);
    blurShader->use();

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, ssaoRawTexture);
    blurShader->setInt("ssaoInput", 0);

    Display.getRenderer().drawQuad();

    glBindFramebuffer(GL_FRAMEBUFFER, 0);
}