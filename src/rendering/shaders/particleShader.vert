#version 420 core
layout (location = 0) in vec2 quadOffset;
layout (location = 1) in vec2 inTextureCoords;
layout (location = 2) in vec3 instancedOffset;
layout (location = 3) in float size;
layout (location = 4) in vec4 color;

out vec2 vxTextureCoords;
out vec4 particleColor;

uniform mat4 projection;
uniform mat4 view;
uniform vec3 cameraPosition;

void main() {

    vxTextureCoords = inTextureCoords;
    particleColor = color;

    vec3 particleCenter = instancedOffset;
    vec3 cameraForward = normalize(cameraPosition - particleCenter);
    vec3 cameraUp = vec3(0.0, 1.0, 0.0);
    vec3 cameraRight = normalize(cross(cameraUp, cameraForward));
    cameraUp = cross(cameraForward, cameraRight);

    vec3 vertexPosition = particleCenter 
                        + cameraRight * quadOffset.x * size
                        + cameraUp * quadOffset.y * size;

    gl_Position = projection * view * vec4(vertexPosition, 1.0);
}