#version 420 core

in vec2 vxTextureCoords;
in vec4 particleColor;

out vec4 FragColor;

uniform sampler2D rainTexture;

void main()
{
    FragColor = texture(rainTexture, vxTextureCoords) * particleColor;
}