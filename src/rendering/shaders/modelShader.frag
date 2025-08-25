#version 420 core

out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D checkerboard;

void main() {  
    FragColor = texture(checkerboard, TexCoords);
}