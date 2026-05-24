#pragma once
#include "core/PrecompiledHeader.hpp"



using UniformValue = std::variant<
    int, 
    float, 
    glm::vec2, 
    glm::vec3, 
    glm::vec4, 
    glm::mat3, 
    glm::mat4
>;

struct UniformData {
    std::string name;
    UniformValue value;
    bool isDirty;
    UniformData(std::string name, UniformValue value, bool isDirty = true)
        :   name(name), value(value), isDirty(isDirty) {}
    UniformData() : name("null"), value(0), isDirty(false) {}
};

struct TextureUniformData {
    std::string name;
    GLuint value;
    bool isDirty;
    TextureUniformData(std::string name, GLuint textureID, bool isDirty = true)
        :   name(name), value(textureID), isDirty(isDirty) {}
    TextureUniformData() : name("null"), value(0), isDirty(false) {}
};
