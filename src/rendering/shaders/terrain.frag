#version 420 core
#extension GL_ARB_texture_query_levels : require

layout(std140, binding = 0) uniform CascadeData {
    mat4 lightSpaceMatrices[4];  // bump alongside ShadowState::shadowCascadeCount
    vec4 cascadeSplits;
};

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

in vec3 teNormal;
in vec3 teWorldPos;
in float teViewSpaceDepth;

uniform vec3 viewPos;
uniform sampler2D textureNormal;
uniform sampler2D textureRoughness;
uniform sampler2D ssaoBlurTexture;
uniform sampler2D textureDiffuse;
uniform sampler2D generatedNormalMap;
uniform sampler2D generatedTangentMap;
uniform sampler2D generatedBitangentMap;
uniform sampler2DArray shadowMapArray;
uniform samplerCube irradianceMap;
uniform sampler2D textureAO;
uniform float globalMinHeight;
uniform float globalMaxHeight;
uniform vec3 sunPosition;
uniform vec2 worldMin;
uniform vec2 worldMax;
uniform float screenWidth;
uniform float screenHeight;
uniform vec3 lightColor;
uniform float ambientStrength;

vec3 lightDir = normalize(sunPosition);

float tileScale = 720.0;

const float metalness = 0.0;
float roughness;

// PBR
float D_GGX(vec3 N, vec3 H, float roughness) {
    float a = roughness * roughness;
    float a2 = a * a;
    float NdotH = max(dot(N, H), 0.0);
    float NdotH2 = NdotH * NdotH;
    float denom = NdotH2 * (a2 - 1.0) + 1.0;
    return a2 / (3.14159265359 * denom * denom);
}

float G_SchlickGGX(float NdotV, float roughness) {
    float r = (roughness + 1.0);
    float k = (r * r) / 8.0;
    return NdotV / (NdotV * (1.0 - k) + k);
}

float G_Smith(vec3 N, vec3 V, vec3 L, float roughness) {
    float NdotV = max(dot(N, V), 0.0);
    float NdotL = max(dot(N, L), 0.0);
    float ggx2 = G_SchlickGGX(NdotV, roughness);
    float ggx1 = G_SchlickGGX(NdotL, roughness);
    return ggx1 * ggx2;
}

vec3 F_Schlick(float cosTheta, vec3 F0) {
    vec3 Fmax = max(vec3(1.0 - roughness), F0);  // no "F0 +" prefix
    return F0 + (Fmax - F0) * pow(1.0 - cosTheta, 5.0);
}

vec3 getPBRLighting(vec3 normal, vec3 viewDir, vec3 albedo) {
    vec3 H = normalize(viewDir + lightDir);

    float NdotL = max(dot(normal, lightDir), 0.0);
    float NdotV = max(dot(normal, viewDir), 0.0);

    float D = D_GGX(normal, H, roughness);
    float G = G_Smith(normal, viewDir, lightDir, roughness);

    vec3 F0 =
        mix(vec3(0.04), albedo,
            metalness);  // 0.04 ≈ typical dielectric reflectance; metals use their albedo as F0
    vec3 F = F_Schlick(max(dot(H, viewDir), 0.0), F0);

    vec3 specular = (D * G * F) /
                    (4.0 * NdotV * NdotL + 0.001);  // add small epsilon to prevent division by zero

    vec3 kD = (vec3(1.0) - F) * (1.0 - metalness);
    vec3 diffuse = kD * albedo / 3.14159265;

    return (diffuse + specular) * lightColor * NdotL;
}

// SHADOW

float calculateShadow(vec3 fragPosWorld, vec3 normal) {
    // cascadeSplits holds each cascade's far-edge view-space depth (cascadeSplits[3] ==
    // shadowFarPlane); only the first 3 boundaries need checking since anything past
    // cascadeSplits[2] falls into the last cascade (index 3) by elimination.
    int cascadeIndex = 0;
    for (int i = 0; i < 3; ++i) {
        if (teViewSpaceDepth > cascadeSplits[i]) cascadeIndex = i + 1;
    }

    vec4 lightSpacePos = lightSpaceMatrices[cascadeIndex] * vec4(fragPosWorld, 1.0);

    vec3 projCoords = lightSpacePos.xyz / lightSpacePos.w;
    projCoords = projCoords * 0.5 + 0.5;

    // Outside the ortho box, projCoords.z isn't bounded to [0,1] the way a real sampled depth
    // is (texture reads always return a value in-range, real data or the 1.0 border) -- without
    // clamping, currentDepth can exceed every possible pcfDepth, so every out-of-box fragment
    // would register as "in shadow" instead of inheriting the border's "not in shadow" default.
    float currentDepth = clamp(projCoords.z, 0.0, 1.0);
    float bias = max(0.05 * (1.0 - dot(normal, lightDir)), 0.003);

    float shadow = 0.0;
    vec2 texelSize = 1.0 / vec2(textureSize(shadowMapArray, 0).xy);
    for (int x = -1; x <= 1; ++x) {
        for (int y = -1; y <= 1; ++y) {
            float pcfDepth =
                texture(shadowMapArray, vec3(projCoords.xy + vec2(x, y) * texelSize, cascadeIndex))
                    .r;
            shadow += (currentDepth - bias > pcfDepth) ? 0.2 : 1.0;
        }
    }
    return shadow / 9.0;  // averaged over the 3x3 neighborhood
}

// ALBEDO

float hash21(vec2 p) {
    p = fract(p * vec2(123.34, 456.21));
    p += dot(p, p + 45.32);
    return fract(p.x * p.y);
}

// Rotates the fractional (per-tile) part of uv by a random angle chosen per integer tile ID,
// so adjacent repeats of the tiling texture no longer line up identically.
vec3 sampleRotatedTile(sampler2D tex, vec2 uv) {
    vec2 tileId = floor(uv);
    float angle = hash21(tileId) * 6.2831853;
    float s = sin(angle);
    float c = cos(angle);
    vec2 centered = fract(uv) - 0.5;
    vec2 rotated = vec2(centered.x * c - centered.y * s, centered.x * s + centered.y * c) + 0.5;
    return texture(tex, rotated).rgb;
}

vec3 getAlbedoColor(vec2 worldUV) {
    vec2 tiledUV = worldUV * tileScale;
    vec2 tiledUVFar = worldUV * (tileScale * 0.10);  // <-- different frequency

    float mipLevel = textureQueryLod(textureDiffuse, tiledUV).x;
    float maxMip = float(textureQueryLevels(textureDiffuse) - 1);
    float blendFactor = clamp(mipLevel / maxMip, 0.0, 1.0);

    vec3 albedoNear = texture(textureDiffuse, tiledUV).rgb;
    vec3 albedoFar =
        texture(textureDiffuse, tiledUVFar).rgb;  // let auto-mip handle this UV's LOD too

    return mix(albedoNear, albedoFar, blendFactor);
}

void main() {
    vec2 worldUV = (teWorldPos.xz - worldMin) / (worldMax - worldMin);
    roughness = texture(textureRoughness, worldUV * tileScale).r;
    vec2 screenUV = vec2(gl_FragCoord.xy / vec2(screenWidth, screenHeight));
    // Macro normal + full TBN basis, all sampled directly from the compute-generated maps
    // (compute.comp builds N, T, B as an orthonormal set).
    vec3 T = normalize(texture(generatedTangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 B = normalize(texture(generatedBitangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 geometryNormal = teNormal;  // already normalized in tesselation shader;
    vec3 mapNormal = texture(textureNormal, worldUV * tileScale).rgb * 2.0 - 1.0;
    float ao = texture(textureAO, worldUV * tileScale).r;

    mat3 TBN = mat3(T, B, geometryNormal);

    vec3 N = normalize(TBN * (texture(textureNormal, worldUV * tileScale).rgb * 2.0 - 1.0));

    vec3 blendedNormal = mix(N, geometryNormal, 0.5);

    vec3 baseColor = getAlbedoColor(worldUV);

    float NdotL = max(dot(blendedNormal, lightDir), 0.0);

    vec3 viewDir = normalize(viewPos - teWorldPos);
    vec3 Lo = getPBRLighting(blendedNormal, viewDir, baseColor);
    vec3 ssao = texture(ssaoBlurTexture, screenUV).rgb;
    // float fresnel = pow(1.0 - max(dot(viewDir, blendedNormal), 0.0), 5.0); commenting this out
    // because it produces a very strong rim light effect that looks bad on terrain vec3 rimLight =
    // lightColor * fresnel * 0.05 * NdotL;
    vec3 irradiance = texture(irradianceMap, blendedNormal).rgb;
    vec3 diffuseAmbient = irradiance * baseColor * ambientStrength * (1.0 - metalness) * ao * ssao;

    float shadow = calculateShadow(teWorldPos, geometryNormal);
    Lo *= shadow;

    vec3 result = Lo + diffuseAmbient;

    FragColor = vec4(result, 1.0);  // 5 (F_Schlick result, vec3)
    BrightColor = vec4(0.0);
}