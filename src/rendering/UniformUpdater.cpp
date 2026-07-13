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
#include "rendering/ShadowState.hpp"
#include "rendering/Texture.hpp"
#include "rendering/sky/SunHelper.hpp"

glm::mat4 UniformUpdater::calculateModelMatrix(entt::entity entity) {
    if (Registry.all_of<SunState>(entity)) {
        auto& sunState = Registry.get<SunState>(entity);
        glm::mat4 T = glm::translate(glm::mat4(1.f), sunState.position);
        return T;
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
    updateUniform(UniformData("model", modelMatrix), shader);

    updateUniform(UniformData("globalMinHeight", EnvironmentState::globalMinHeight), shader);
    updateUniform(UniformData("globalMaxHeight", EnvironmentState::globalMaxHeight), shader);
    updateUniform(UniformData("worldMin", EnvironmentState::worldMin), shader);
    updateUniform(UniformData("worldMax", EnvironmentState::worldMax), shader);

    CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
    updateUniform(UniformData("viewPos", cameraState.cameraPosition), shader);

    glm::vec3 sunPosition;
    glm::vec3 sunColour;
    SunHelper::updateSunPosition(sunPosition, sunColour);

    updateUniform(UniformData("sunPosition", sunPosition), shader);
    updateUniform(UniformData("lightColor", sunColour), shader);

    updateUniform(UniformData("lightSpaceMatrix", ShadowState::lightSpaceMatrix), shader);
    glActiveTexture(GL_TEXTURE0 + ShadowState::shadowMapTextureUnit);
    glBindTexture(GL_TEXTURE_2D, ShadowState::shadowMapTexture);
    shader->setInt("shadowMap", ShadowState::shadowMapTextureUnit);
}

void UniformUpdater::updateUniforms(const Renderable& renderable, entt::entity entity) {
    auto& currentLayer = renderable.layer;
    ShaderProgram* shader = Display.getShaderProgramFromID(renderable.shaderID);

    switch (currentLayer) {
        case RenderLayer::Sun: {
            CameraState& cameraState = Registry.get<CameraState>(CameraController::activeCamera);
            updateUniform(UniformData("viewPos", cameraState.cameraPosition), shader);

            if (!Registry.all_of<SunState>(entity)) return;
            SunState& sunState = Registry.get<SunState>(entity);
            if (sunState.position.y < -SunHelper::radius) return;

            SunHelper::updateSunPosition(sunState.position, sunState.colour);

            glm::mat4 model = calculateModelMatrix(entity);
            updateUniform(UniformData("model", model), shader);

            // std::cout << "sunPosition: (" << sunPosition.x << ", " << sunPosition.y << ",
            // " << sunPosition.z << ")" << std::endl;
            updateUniform(UniformData("sunColour", sunState.colour), shader);
            updateUniform(UniformData("intensity", 1.0f), shader);

            break;
        }
        case RenderLayer::Skybox: {
            glm::mat4 modelMatrix = calculateModelMatrix(entity);
            updateUniform(UniformData("model", modelMatrix), shader);

            break;
        }
        default: {
            glm::mat4 modelMatrix = calculateModelMatrix(entity);
            updateUniform(UniformData("model", modelMatrix), shader);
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
            updateUniform(UniformData("viewPos", cameraState.cameraPosition), shader);

            // std::cout << "sunPosition: (" << sunPosition.x << ", " << sunPosition.y << ",
            // " << sunPosition.z << ")" << std::endl;
            glm::vec3 sunPosition;
            glm::vec3 sunColour;
            SunHelper::updateSunPosition(sunPosition, sunColour);

            updateUniform(UniformData("lightPos", sunPosition), shader);
            updateUniform(UniformData("lightColor", sunColour), shader);

            if (mesh.hasNormalMap) {
                updateUniform(UniformData("useNormalMap", 1), shader);
            } else {
                updateUniform(UniformData("useNormalMap", 0), shader);
            }

            break;
        }
        default: {
            break;
        }
    }
}

void UniformUpdater::updateGlobalUniforms(ShaderProgram* shader) {
    auto& cam = Registry.get<CameraState>(Registry.view<CameraState>().front());

    updateUniform(UniformData("view", glm::lookAtRH(cam.cameraPosition,
                                                    cam.cameraPosition + cam.cameraForward,
                                                    CameraConstants::WORLD_UP_AXIS)),
                  shader);
    updateUniform(UniformData("projection", Display.getPerspectiveMatrix()), shader);
}

void UniformUpdater::updateUniform(const UniformData& uniform, ShaderProgram* shader) {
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
