#include "UniformManager.hpp"
#include "rendering/ShaderProgram.hpp"
#include "core/Core.hpp"
#include "rendering/CameraManager.hpp"
#include "rendering/DisplayManager.hpp"

UniformData& UniformManager::findOrCreateUniform(ShaderProgram* shader, const std::string& name, UniformType type, size_t id) {
    auto& shaderMap = uniformRegistry[shader];
    
    auto& uniformVector = shaderMap[id];
    
    for (auto& uniform : uniformVector) {
        if (uniform.name == name) {
            uniform.type = type;
            uniform.updated = false;
            return uniform;
        }
    }
    
    uniformVector.emplace_back(UniformData{name, type, true, id, {}});
    return uniformVector.back();
}

void UniformManager::setUniform(ShaderProgram* shader, const std::string& name, float* value, size_t id) {
    auto& uniformIt = findOrCreateUniform(shader, name, UniformType::Float);
    uniformIt->second.value.f = value;
}

void UniformManager::setUniform(ShaderProgram* shader, const std::string& name, int* value, size_t id) {
    auto& uniform = findOrCreateUniform(shader, name, UniformType::Int);
    uniform.value.i = value;
}

void UniformManager::setUniform(ShaderProgram* shader, const std::string& name, bool* value, size_t id) {
    auto& uniform = findOrCreateUniform(shader, name, UniformType::Bool);
    uniform.value.b = value;
}

void UniformManager::setUniform(ShaderProgram* shader, const std::string& name, glm::vec2* value, size_t id) {
    auto& uniform = findOrCreateUniform(shader, name, UniformType::Vec2);
    uniform.value.v2 = value;
}

void UniformManager::setUniform(ShaderProgram* shader, const std::string& name, glm::vec3* value, size_t id) {
    auto& uniform = findOrCreateUniform(shader, name, UniformType::Vec3);
    uniform.value.v3 = value;
}

void UniformManager::setUniform(ShaderProgram* shader, const std::string& name, glm::vec4* value, size_t id) {
    auto& uniform = findOrCreateUniform(shader, name, UniformType::Vec4);
    uniform.value.v4 = value;
}

void UniformManager::setUniform(ShaderProgram* shader, const std::string& name, glm::mat4* value, size_t id) {
    auto& uniform = findOrCreateUniform(shader, name, UniformType::Mat4);
    uniform.value.m4 = value;
}


void UniformManager::updateShaderUniforms(ShaderProgram* targetShader, size_t id) {
    auto it = uniformRegistry.find(targetShader);
    auto uniformMap = it->second;

    auto uniformIt = uniformMap.find(id);

    // this check should never fail
    if (it != uniformRegistry.end()) {
        for (auto& uniform : it->second) {
            if (!uniform.updated) {
                updateUniform(targetShader, uniform);
                uniform.updated = true;
            }
        }
    }
}

void UniformManager::updateUniform(ShaderProgram* shader, const UniformData& uniform)
{
    switch (uniform.type)
    {
        case UniformType::Float:
            shader->setFloat(uniform.name, uniform.value.f);
            break;
        
        case UniformType::Int:
            shader->setInt(uniform.name, uniform.value.i);
            break;
        
        case UniformType::Bool:
            shader->setBool(uniform.name, uniform.value.b);
            break;
        
        case UniformType::Vec2:
            shader->setVec2(uniform.name, uniform.value.v2);
            break;
        
        case UniformType::Vec3:
            shader->setVec3(uniform.name, uniform.value.v3);
            break;
        
        case UniformType::Vec4:
            shader->setVec4(uniform.name, uniform.value.v4);
            break;
        
        case UniformType::Mat4:
            shader->setMat4(uniform.name, uniform.value.m4);
            break;
        
        default:
            std::cerr << "Unsupported uniform type for uniform: " << uniform.name << std::endl;
            break;
    }
}