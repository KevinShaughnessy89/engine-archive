#version 420 core

out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D checkerboard;

void main() {  
    FragColor = vec4(1.0, 1.0, 1.0, 1.0);
}