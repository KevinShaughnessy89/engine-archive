#version 420 core
#extension GL_ARB_texture_query_levels : require

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

in vec3 FragPos;
in vec2 TexCoords;
in vec3 ViewPos;

uniform sampler2D normalDetail;
uniform sampler2D terrain_albedo;
uniform sampler2D generatedNormalMap;
uniform sampler2D generatedTangentMap;
uniform sampler2D generatedBitangentMap;
uniform sampler2D shadowMap;
uniform mat4 lightSpaceMatrix;
uniform float globalMinHeight;
uniform float globalMaxHeight;
uniform vec3 sunPosition;
uniform vec2 worldMin;
uniform vec2 worldMax;
uniform vec3 lightColor;
uniform float ambientStrength;

vec3 lightDir = normalize(sunPosition);

float tileScale = 100.0;

vec3 getSpecularReflection(vec3 normal, vec3 viewDir, float grassWeight) {
    vec3 reflectDir = reflect(-lightDir, normal);
    float specAngle = max(dot(reflectDir, viewDir), 0.0);
    float specularFactor = pow(specAngle, 32.0);
    float specularStrength = 0.03;
    return lightColor * specularFactor * specularStrength;
}

vec3 getDiffuseLighting(vec3 normal) {
    float diffuseStrength = 0.80;
    float diff = max(dot(normalize(lightDir), normal), 0.0);
    return lightColor * diff * diffuseStrength;
}

float calculateShadow(vec3 fragPosWorld, vec3 normal) {
    vec4 fragPosLightSpace = lightSpaceMatrix * vec4(fragPosWorld, 1.0);
    vec3 projCoords = fragPosLightSpace.xyz / fragPosLightSpace.w;
    projCoords = projCoords * 0.5 + 0.5;

    float currentDepth = projCoords.z;
    float bias = max(0.05 * (1.0 - dot(normal, lightDir)), 0.005);

    float shadow = 0.0;
    vec2 texelSize = 1.0 / textureSize(shadowMap, 0);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth = texture(shadowMap, projCoords.xy + vec2(x, y) * texelSize).r;
            shadow += (currentDepth - bias > pcfDepth) ? 0.5 : 1.0;
        }
    }
    return shadow / 9.0;  // averaged over the 3x3 neighborhood
}

vec3 getAlbedoColor(vec2 worldUV) {
    vec2 tiledUV = worldUV * tileScale;
    float mipLevel = textureQueryLod(terrain_albedo, tiledUV).x;

    vec3 albedoNear = texture(terrain_albedo, tiledUV).rgb;
    vec3 albedoFar = texture(terrain_albedo, worldUV * 8.0).rgb;  // coarse tiling, same texture

    float maxMip = float(textureQueryLevels(terrain_albedo) - 1);

    float blendFactor = clamp(mipLevel / maxMip, 0.0, 1.0);

    return mix(albedoNear, albedoFar, blendFactor);
}

void main() {
    vec2 worldUV = (FragPos.xz - worldMin) / (worldMax - worldMin);

    // Macro normal + full TBN basis, all sampled directly from the compute-generated maps
    // (compute.comp builds N, T, B as an orthonormal set).
    vec3 T = normalize(texture(generatedTangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 B = normalize(texture(generatedBitangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 geometryNormal = normalize(texture(generatedNormalMap, worldUV).rgb * 2.0 - 1.0);
    vec3 mapNormal = texture(normalDetail, worldUV * tileScale).rgb * 2.0 - 1.0;

    mat3 TBN = mat3(T, B, geometryNormal);

    vec3 N = normalize(TBN * mapNormal);

    vec3 blendedNormal = mix(N, geometryNormal, 0.5);

    vec3 baseColor = getAlbedoColor(worldUV);

    vec3 viewDir = normalize(ViewPos - FragPos);
    vec3 diffuse = getDiffuseLighting(N);
    vec3 specular = getSpecularReflection(N, viewDir, 0.0);
    float fresnel = pow(1.0 - max(dot(viewDir, N), 0.0), 5.0);
    vec3 rimLight = lightColor * fresnel * 0.05;

    // Ambient represents indirect/sky light and shouldn't be shadowed, so the factor is applied
    // to diffuse/specular only, before getDaylightInfusedColor mixes in ambientStrengthDay.
    float shadow = calculateShadow(FragPos, geometryNormal);
    diffuse *= shadow;
    specular *= shadow;

    vec3 result = baseColor * (ambientStrength + diffuse) + specular + rimLight;

    FragColor = vec4(result, 1.0);
    BrightColor = vec4(0.0);
}