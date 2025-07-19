#version 420 core

layout (location = 0) in vec4 position;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 inTexCoords;

out vec2 texCoords;
out vec3 lightingNormal;
out vec3 fragPos;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 inverseTranspose;

void main() {
    texCoords = inTexCoords;
    lightingNormal = inverseTranspose * normal;
    fragPos = vec3(model * position);
    gl_Position = projection * view * model * position;
}