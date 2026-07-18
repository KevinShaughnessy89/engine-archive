#version 420 core
out vec4 FragColor;
in vec2 TexCoords;

uniform sampler2D sceneTex;
uniform sampler2D bloomBlur;
float exposure = 0.75;  // example value, adjust as needed

void main() {
    vec3 hdrColor = texture(sceneTex, TexCoords).rgb;

    vec3 bloom = texture(bloomBlur, TexCoords).rgb;
    hdrColor += bloom;  // additive blending

    // optional tone mapping
    vec3 result = vec3(1.0) - exp(-hdrColor * exposure);
    FragColor = vec4(result, 1.0);
}
