#version 420 core

in vec4 particleColor;

out vec4 FragColor;

uniform sampler2D rainTexture;

void main()
{
    FragColor = vec4(1.0, 1.0, 1.0, 1.0);
}