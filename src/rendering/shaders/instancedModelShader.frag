#version 420 core

out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D textureDiffuse;

void main() {
    vec4 tex = texture(textureDiffuse, TexCoords);
    if (tex.a < 0.5) discard;
    FragColor = tex;
}
