#version 420 core
out vec4 FragColor;

in vec3 normalizedPosition;
in vec3 rawPosition;
in vec3 worldPosition;
in vec2 TexCoords;

uniform samplerCube skyboxTexture;

uniform float time;
uniform vec3 sunDirection;  // Will be calculated on CPU
uniform vec3 colour;
uniform float size;
uniform float intensity;

// Sky colors
uniform vec3 top;
uniform vec3 horizon;
uniform vec3 bottom;

// Simple noise function for sun corona effect
float noise(vec2 uv) {
    return fract(sin(dot(uv, vec2(12.9898, 78.233))) * 43758.5453);
}

vec3 calculateSkyGradient() {
    float y = TexCoords.y;

    // 1. Sky color gradient based on sun height
    vec3 finalColor = horizon;

    if (sunDirection.y > 0.0) {
        float topBlend = smoothstep(0.0, 0.2, sunDirection.y);
        finalColor = mix(horizon, top, topBlend);
    } else {
        float bottomBlend = smoothstep(0.0, 0.2, -sunDirection.y);
        finalColor = mix(horizon, bottom, bottomBlend);
    }

    // 2. Add brightness glow near the horizon when sun is low
    float horizonGlow = 1.0 - abs(y - 0.5) / 0.5;                     // peak at y=0.5
    horizonGlow = smoothstep(0.0, 0.2, horizonGlow);                  // soften edges

    float sunFade = 1.0 - smoothstep(0.0, 0.2, abs(sunDirection.y));  // 1 when sun at horizon

    float brightnessFactor = mix(1.0, 5.0, horizonGlow * sunFade);    // brighten only when both apply

    return finalColor * brightnessFactor;
}




vec3 calculateSun(vec3 dir) {
    // Calculate angle between view direction and sun direction
    float sunDot = dot(dir, sunDirection);
    
    // Sun disk
    float sunMask = smoothstep(size - 0.01, size, sunDot);
    
    // Sun glow/corona - larger, softer falloff
    float glowSize = size * 3.0;
    float sunGlow = smoothstep(0.0, glowSize, sunDot);
    sunGlow = pow(sunGlow, 2.0);
    
    // Add some noise to the corona for more interesting look
    vec2 noiseUV = dir.xz * 10.0 + time * 0.1;
    float coronaNoise = noise(noiseUV) * 0.3 + 0.7;
    sunGlow *= coronaNoise;
    
    // Combine sun disk and glow
    vec3 sunContribution = colour * intensity * (sunMask + sunGlow * 0.5);
    
    return sunContribution;
}


void main() {
    vec4 skyTexture = texture(skyboxTexture, rawPosition);

    vec3 normalizedPositionNorm = normalize(normalizedPosition);
    
    // Calculate base sky colour
    vec3 skyColor = calculateSkyGradient();
    
    // Add sun
    vec3 sunContribution = calculateSun(normalizedPosition);
    
    // Combine sky and sun
    vec3 finalColor = skyColor + sunContribution;
    
    // Simple tone mapping
    finalColor = finalColor / (finalColor + vec3(1.0));
    
    // Gamma correction
    finalColor = pow(finalColor, vec3(1.0/2.2));
    
    FragColor = vec4(finalColor, 1.0) * skyTexture;
}