#version 420 core

layout(location = 0) out vec4 FragColor;      // Final scene color
layout(location = 1) out vec4 BrightColor;    // Only emissive parts

in vec3 FragPos; // world-space position
in vec3 N;
in vec3 B;
in vec3 T;
in vec2 TexCoords;
in vec3 ViewPos;

uniform usampler2D biomeTexture;
uniform sampler2D detailNormalDirt;
uniform sampler2D detailNormalGrass;
uniform sampler2D generatedNormalMap;  // The generated normal map
uniform vec3 sunPosition;

const int tileCount = 10;

vec3 lightDir = normalize(-sunPosition);

const float ambientStrengthDay = 0.65;
const float ambientStrengthNight = 0.40;

const float minHeight = 0.0;
const float maxHeight = 40.0;

const vec3 lightColor = vec3(1.0, 0.9, 0.7);

vec3 getTerrainGradient(float height, vec3 low, vec3 mid, vec3 high, vec3 top) {
    float t = clamp((height - minHeight) / (maxHeight - minHeight), 0.0, 1.0);
    if (t < 0.25) return mix(low, mid, t / 0.25);
    else if (t < 0.6) return mix(mid, high, (t - 0.25) / 0.35);
    else return mix(high, top, (t - 0.6) / 0.4);
}

uint getBiomeId(vec2 worldXZ) {
    ivec2 position = ivec2(floor(worldXZ));
    return texelFetch(biomeTexture, position, 0).r;
}

vec3 getDetailNormal(uint biomeId, vec2 texCoords, mat3 TBN) {
    vec3 detail1 = texture(detailNormalDirt, texCoords * 128.0 * tileCount).xyz;   // Large features
    vec3 detail2 = texture(detailNormalDirt, texCoords * 512.0 * tileCount).xyz;   // Medium features  
    vec3 detail3 = texture(detailNormalDirt, texCoords * 2048.0 * tileCount).xyz;  // Fine details
    return mix(mix(detail1, detail2, 0.4), detail3, 0.2);
}


vec3 getBlendedNormal(vec3 geometryNormal, vec3 detailNormal) {
    return normalize(mix(geometryNormal, detailNormal, 0.5));
}

vec3 getSpecularReflection(vec3 normal, vec3 viewDir) {
    vec3 reflectDir = reflect(-lightDir, normal);
    float specAngle = max(dot(reflectDir, viewDir), 0.0);
    float specularFactor = pow(specAngle, 2); // shininess
    return lightColor * 0.5 * specularFactor; // ks 
}

vec3 getDiffuseLighting(vec3 normal) {
    float diff = max(dot(normalize(-lightDir), normal), 0.0);
    return normalize(-lightDir) * diff;
}

vec3 getBiomeColor(uint biomeId, float height) {
    if (biomeId >= 0 && biomeId <= 2) {
        vec3 low = vec3(0.60, 0.50, 0.35);
        vec3 mid = vec3(0.45, 0.37, 0.25);
        vec3 high = vec3(0.50, 0.50, 0.50);
        vec3 top = vec3(0.70, 0.70, 0.70);
        return getTerrainGradient(height, low, mid, high, top);
    } else if (biomeId >= 3 && biomeId <= 5) {
        vec3 low = vec3(0.45, 0.42, 0.40);
        vec3 mid = vec3(0.60, 0.60, 0.60);
        vec3 high = vec3(0.90, 0.90, 0.95);
        vec3 top = vec3(0.95, 0.96, 0.98);
        return getTerrainGradient(height, low, mid, high, top);
    } else if (biomeId >= 6 && biomeId <= 8) {
        vec3 low = vec3(0.13, 0.55, 0.13);
        vec3 mid = vec3(0.25, 0.70, 0.25);
        vec3 high = vec3(0.55, 0.55, 0.55);
        vec3 top = vec3(1.00, 1.00, 1.00);
        return getTerrainGradient(height, low, mid, high, top);
    } else if (biomeId >= 9 && biomeId <= 11) {
        vec3 low = vec3(0.93, 0.85, 0.62);
        vec3 mid = vec3(0.85, 0.76, 0.45);
        vec3 high = vec3(0.65, 0.55, 0.35);
        vec3 top = vec3(0.78, 0.72, 0.55);
        return getTerrainGradient(height, low, mid, high, top);
    } else if (biomeId == 12) {
        return vec3(0.0, 1.0, 0.0); // special biome
    } else {
        return vec3(1.0, 0.0, 0.0); // error/default
    }
}

void main() {

    vec3 generatedNormal = texture(generatedNormalMap, TexCoords).xyz;
    generatedNormal = normalize(generatedNormal * 2.0 - 1);

    float height = FragPos.y;

    vec3 ambientDay = ambientStrengthDay * lightColor;
    vec3 ambientNight = ambientStrengthNight * lightColor;

    uint biomeId = getBiomeId(FragPos.xz);

    mat3 TBN = mat3(normalize(T), normalize(B), normalize(N));
    vec3 detailNormal = getDetailNormal(biomeId, TexCoords, TBN);

    vec3 finalNormal = getBlendedNormal(generatedNormal, detailNormal);

    vec3 viewDir = normalize(ViewPos - FragPos);
    vec3 diffuse = getDiffuseLighting(finalNormal);
    vec3 specular = getSpecularReflection(finalNormal, viewDir);

    vec3 baseColor = getBiomeColor(biomeId, height);

    vec3 result = sunPosition.y > 0 ? (baseColor + specular) * (diffuse + ambientDay) : baseColor * ambientNight;

    FragColor = vec4(result, 1.0); 
    BrightColor = vec4(0.0);
}
