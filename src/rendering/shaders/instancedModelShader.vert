#version 420 core

layout(location = 0) in vec3 position;
layout(location = 7) in vec3 normal;
layout(location = 8) in vec3 tangent;
layout(location = 9) in vec3 bitangent;
layout(location = 1) in vec2 inTexCoords;
layout(location = 2) in vec3 instancePosition;
layout(location = 3) in float size;
layout(location = 4) in vec4 color;
layout(location = 5) in vec2 skew;
layout(location = 6) in float rotation;

uniform mat4 view;
uniform mat4 projection;

out vec2 TexCoords;
out vec3 Normal;
out vec3 FragPos;
out mat3 TBN;

mat3 rotationY(float angle) {
    float c = cos(angle);
    float s = sin(angle);

    return mat3(c, 0, s, 0, 1, 0, -s, 0, c);
}

void main() {

    mat3 rot = rotationY(rotation);
    vec3 scaled = position * size;
    vec3 worldPosition = rot * (position * size) + instancePosition;

    vec3 T = normalize(rot * tangent);
    vec3 B = normalize(rot * bitangent);
    vec3 N = normalize(rot * normal);
    TBN = mat3(T, B, N);

    TexCoords = inTexCoords;
    FragPos = worldPosition;
    Normal = normal;
    gl_Position = projection * view * vec4(worldPosition, 1.0);
}
