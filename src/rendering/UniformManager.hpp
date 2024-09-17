#pragma once

#include "core/PrecompiledHeader.hpp"
#include "rendering/ShaderBatch.hpp"

class ShaderProgram;

enum class UniformType {Float, Int, Bool, Vec2, Vec3, Vec4, Mat4};

struct UniformData {
    std::string name;
    UniformType type;
    bool isDirty;
    int objectID;
    union ValuePtr {
        float* f;
        int* i;
        bool* b;
        glm::vec2* v2;
        glm::vec3* v3;
        glm::vec4* v4;
        glm::mat4* m4;
    } value;
};

class UniformManager {

    public:
        UniformManager() {}
        // objectID == 0 for global shader uniforms
        void setUniform(ShaderProgram* shader, const std::string& name, float* value, size_t id = 0);
        void setUniform(ShaderProgram* shader, const std::string& name, int* value, size_t id = 0);
        void setUniform(ShaderProgram* shader, const std::string& name, bool* value, size_t id = 0);
        void setUniform(ShaderProgram* shader, const std::string& name, glm::vec2* value, size_t id = 0);
        void setUniform(ShaderProgram* shader, const std::string& name, glm::vec3* value, size_t id = 0);
        void setUniform(ShaderProgram* shader, const std::string& name, glm::vec4* value, size_t id = 0;
        void setUniform(ShaderProgram* shader, const std::string& name, glm::mat4* value, size_t id = 0);

        UniformData& findOrCreateUniform(ShaderProgram* shader, const std::string& name, UniformType type, size_t id);
        void updateShaderUniforms(ShaderProgram* targetShader, size_t id);
        void updateUniform(ShaderProgram* shader, const UniformData& uniform);

    private:
        std::unordered_map<ShaderProgram*, std::unordered_map<size_t, std::vector<UniformData>>> uniformRegistry;
};