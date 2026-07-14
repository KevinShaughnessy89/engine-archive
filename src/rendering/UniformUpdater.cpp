#include "UniformUpdater.hpp"

#include "CameraConstants.hpp"
#include "ShaderProgram.hpp"
#include "components/environment/SkyState.hpp"
#include "components/physics/PhysicsComponents.hpp"
#include "components/rendering/CameraState.hpp"
#include "components/rendering/SunState.hpp"
#include "core/Core.hpp"
#include "environment/EnvironmentState.hpp"
#include "rendering/CameraController.hpp"
#include "rendering/DisplayManager.hpp"
#include "rendering/InstancedModel.hpp"
#include "rendering/ModelLoader.hpp"
#include "rendering/ShadowState.hpp"
#include "rendering/Texture.hpp"
#include "rendering/sky/SunHelper.hpp"

glm::mat4 UniformUpdater::calculateModelMatrix(entt::entity entity) {
    if (Registry.all_of<SunState>(entity)) {
        auto& sunState = Registry.get<SunState>(entity);
        auto model = glm::mat4(1.f);
        model = glm::translate(model, sunState.position);
        model = glm::scale(model, glm::vec3(SunHelper::radius));
        return model;
    }
    if (Registry.all_of<Position, Orientation>(entity)) {
        auto& position = Registry.get<Position>(entity).current;
        auto& orientation = Registry.get<Orientation>(entity);
        glm::mat4 T = glm::translate(glm::mat4(1.0f), position);
        glm::mat4 R = glm::mat4(orientation.rotationMatrix);
        return T * R;
    } else {
        return glm::mat4(1.f);
    }
}

void UniformUpdater::updateUniforms(const ChunkRenderable& renderable) {
    ShaderProgram* shader = Display.getShaderProgramFromID(renderable.shaderID);

    glm::mat4 modelMatrix = glm::mat4(1.f);
    updateUniform(UniformData(UniformName::Model, modelMatrix), shader);

    updateUniform(UniformData(UniformName::GlobalMinHeight, EnvironmentState::globalMinHeight),
                  shader);
    updateUniform(UniformData(UniformName::GlobalMaxHeight, EnvironmentState::globalMaxHeight),
                  shader);
    updateUniform(UniformData(UniformName::WorldMin, EnvironmentState::worldMin), shader);
    updateUniform(UniformData(UniformName::WorldMax, EnvironmentState::worldMax), shader);

    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
    updateUniform(UniformData(UniformName::ViewPos, cameraState.cameraPosition), shader);

    SunState& sunState = Registry.get<SunState>(ModelRegistry.getEntity("sun"));

    updateUniform(UniformData(UniformName::SunPosition, sunState.position), shader);
    updateUniform(UniformData(UniformName::LightColor, sunState.sunColor), shader);
    updateUniform(UniformData(UniformName::AmbientStrength, sunState.ambientStrength), shader);

    updateUniform(UniformData(UniformName::LightSpaceMatrix, ShadowState::lightSpaceMatrix),
                  shader);
    glActiveTexture(GL_TEXTURE0 + ShadowState::shadowMapTextureUnit);
    glBindTexture(GL_TEXTURE_2D, ShadowState::shadowMapTexture);
    shader->setInt(toCString(UniformName::ShadowMap), ShadowState::shadowMapTextureUnit);
}

void UniformUpdater::updateUniforms(const Renderable& renderable, entt::entity entity) {
    auto& currentLayer = renderable.layer;
    ShaderProgram* shader = Display.getShaderProgramFromID(renderable.shaderID);

    switch (currentLayer) {
        case RenderLayer::Sun: {
            CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
            updateUniform(UniformData(UniformName::ViewPos, cameraState.cameraPosition), shader);

            if (!Registry.all_of<SunState>(entity)) return;

            SunState& sunState = Registry.get<SunState>(entity);
            SunHelper::updateSunState(sunState);  // Update sky once per render cycle

            if (sunState.position.y < -SunHelper::radius) return;

            glm::mat4 model = calculateModelMatrix(entity);
            updateUniform(UniformData(UniformName::Model, model), shader);

            updateUniform(UniformData(UniformName::SunColor, sunState.sunColor), shader);
            updateUniform(UniformData(UniformName::Intensity, sunState.intensity), shader);

            break;
        }
        case RenderLayer::Skybox: {
            glm::mat4 modelMatrix = calculateModelMatrix(entity);
            updateUniform(UniformData(UniformName::Model, modelMatrix), shader);

            auto& sunState = Registry.get<SunState>(ModelRegistry.getEntity("sun"));

            updateUniform(UniformData(UniformName::SunTopColor, sunState.topColor), shader);
            updateUniform(UniformData(UniformName::SunHorizonColor, sunState.horizonColor), shader);
            updateUniform(UniformData(UniformName::SunBottomColor, sunState.bottomColor), shader);
            updateUniform(UniformData(UniformName::SunPosition, sunState.position), shader);

            break;
        }
        default: {
            glm::mat4 modelMatrix = calculateModelMatrix(entity);
            updateUniform(UniformData(UniformName::Model, modelMatrix), shader);
            break;
        }
    }
}

void UniformUpdater::updateUniforms(const InstancedRenderable& renderable, entt::entity entity,
                                    InstancedMesh& mesh) {
    auto& currentLayer = renderable.layer;
    ShaderProgram* shader = Display.getShaderProgramFromID(renderable.shaderID);

    switch (currentLayer) {
        case RenderLayer::InstancedObjects: {
            CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
            updateUniform(UniformData(UniformName::ViewPos, cameraState.cameraPosition), shader);

            auto sunState = Registry.get<SunState>(ModelRegistry.getEntity("sun"));
            updateUniform(UniformData(UniformName::LightPos, sunState.position), shader);
            updateUniform(UniformData(UniformName::SunColor, sunState.sunColor), shader);
            updateUniform(UniformData(UniformName::SkyColorAverage, sunState.skyColorAverage),
                          shader);

            updateUniform(UniformData(UniformName::AmbientStrength, sunState.ambientStrength),
                          shader);

            if (mesh.hasNormalMap) {
                updateUniform(UniformData(UniformName::UseNormalMap, 1), shader);
            } else {
                updateUniform(UniformData(UniformName::UseNormalMap, 0), shader);
            }

            break;
        }
        default: {
            break;
        }
    }
}

void UniformUpdater::updateGlobalUniforms(ShaderProgram* shader) {
    auto& cam = Registry.get<CameraState>(CameraController::activeCamera);

    updateUniform(
        UniformData(UniformName::View,
                    glm::lookAtRH(cam.cameraPosition, cam.cameraPosition + cam.cameraForward,
                                  CameraConstants::WORLD_UP_AXIS)),
        shader);
    updateUniform(UniformData(UniformName::Projection, Display.getPerspectiveMatrix()), shader);
}

void UniformUpdater::updateUniform(const UniformData& uniform, ShaderProgram* shader) {
    // printVariant(uniform.name, uniform.value);
    const char* name = toCString(uniform.name);

    if (std::holds_alternative<float>(uniform.value)) {
        shader->setFloat(name, std::get<float>(uniform.value));
    }
    if (std::holds_alternative<int>(uniform.value)) {
        shader->setInt(name, std::get<int>(uniform.value));
    }
    if (std::holds_alternative<glm::vec2>(uniform.value)) {
        shader->setVec2(name, std::get<glm::vec2>(uniform.value));
    }
    if (std::holds_alternative<glm::vec3>(uniform.value)) {
        shader->setVec3(name, std::get<glm::vec3>(uniform.value));
    }
    if (std::holds_alternative<glm::vec4>(uniform.value)) {
        shader->setVec4(name, std::get<glm::vec4>(uniform.value));
    }
    if (std::holds_alternative<glm::mat3>(uniform.value)) {
        shader->setMat3(name, std::get<glm::mat3>(uniform.value));
    }
    if (std::holds_alternative<glm::mat4>(uniform.value)) {
        shader->setMat4(name, std::get<glm::mat4>(uniform.value));
    }
}
