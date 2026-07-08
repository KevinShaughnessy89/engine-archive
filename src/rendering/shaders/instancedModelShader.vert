#version 420 core

layout(location = 0) in vec4 position;
layout(location = 1) in vec2 inTexCoords;
layout(location = 2) in vec3 instancePosition;
layout(location = 3) in float size;
layout(location = 4) in vec4 color;
layout(location = 5) in vec2 skew;
layout(location = 6) in float rotation;

uniform mat4 view;
uniform mat4 projection;

out vec2 TexCoords;

void main() {
    float cosR = cos(rotation);
    float sinR = sin(rotation);

    vec3 scaled = position.xyz * size;
    vec3 rotated = vec3(scaled.x * cosR + scaled.z * sinR, scaled.y,
                        -scaled.x * sinR + scaled.z * cosR);
    vec3 worldPosition = instancePosition + rotated;

    TexCoords = inTexCoords;
    gl_Position = projection * view * vec4(worldPosition, 1.0);
}
