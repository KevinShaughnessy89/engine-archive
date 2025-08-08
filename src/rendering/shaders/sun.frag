#version 420 core

layout(location = 0) out vec4 FragColor;      // Final scene color
layout(location = 1) out vec4 BrightColor;    // Only emissive parts

uniform vec3 sunColour;
uniform float intensity;
float bloomMultiplier = 2.0;

void main() {
    FragColor = vec4(sunColour * intensity, 1.0);
    // Bright extraction for bloom
    float brightness = dot(sunColour, vec3(0.2126, 0.7152, 0.0722));
    if (brightness > 0.1) { // using same threshold as your extractor
        float bloomAmount = max(0.0, brightness - 0.1);
        BrightColor = vec4(sunColour * bloomAmount * bloomMultiplier, 1.0);    
    }
    else
        BrightColor = vec4(0.0);
}