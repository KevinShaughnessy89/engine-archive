#version 420 core
out vec4 FragColor;

in vec3 rawPosition;

uniform samplerCube skyboxTexture;

void main() {
    FragColor = texture(skyboxTexture, rawPosition);
}