#version 420 core

layout (location = 0) in vec4 position;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 texCoords;
layout (location = 3) in vec3 tangent;
layout (location = 4) in vec3 bitangent;

out vec3 FragPos;
out vec2 TexCoords;
out vec3 ViewPos;
out vec3 T;
out vec3 B;
out vec3 N;

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform vec3 viewPos;

void main() {
    FragPos = vec3(position);

    gl_Position = projection * view * model * position;

    TexCoords = texCoords;

    ViewPos = viewPos;

    T = tangent;
    B = bitangent;
    N = normal;
}