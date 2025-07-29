#version 420 core

out vec4 FragColor;

uniform vec3 sunColour;
uniform float intensity;

void main() {
    // FragColor = vec4(1.0f, 0.0f, 0.0f, 1.0f);
    FragColor = vec4(sunColour * intensity, 1.0);
}