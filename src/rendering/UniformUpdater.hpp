#pragma once

#include "UniformData.hpp"
#include "components/rendering/ChunkRenderable.hpp"
#include "components/rendering/InstancedRenderable.hpp"
#include "components/rendering/Renderable.hpp"
#include "entt-main/src/entt/entity/fwd.hpp"

class ShaderProgram;

class UniformUpdater {
   public:
    int firstFreeTextureID = 0;

    void updateUniforms(const Renderable& renderable, entt::entity entity);
    void updateUniforms(const InstancedRenderable& renderable, entt::entity entity);
    void updateUniforms(const ChunkRenderable& renderable);
    glm::mat4 calculateModelMatrix(entt::entity entity);

    void updateUniform(const UniformData& uniform, ShaderProgram* shader);
    void updateGlobalUniforms(ShaderProgram* shader);
    void updateTextureUniform(const TextureUniformData uniform, ShaderProgram* shader);
};