#version 420 core

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

in vec3 FragPos;
in vec2 TexCoords;
in vec3 ViewPos;

uniform sampler2D normalDetail;
uniform sampler2D terrain_albedo;
uniform sampler2D generatedTangentMap;
uniform sampler2D generatedBitangentMap;
uniform float globalMinHeight;
uniform float globalMaxHeight;
uniform vec3 sunPosition;
uniform vec2 worldMin;
uniform vec2 worldMax;

// World units per texture repeat. Fixed physical sizes rather than a repeat COUNT spread across
// the streamed-world bounding box (worldMin/worldMax), whose size changes as more chunks load —
// a fixed count there means density silently drifts the farther you explore.
const float albedoWorldTileSize = 100.0;
const float detailWorldTileSize = 200.0;

vec3 lightDir = normalize(sunPosition);

const float ambientStrengthDay = 1.0;
const float ambientStrengthNight = .65;
const vec3 lightColor = vec3(1.0, 0.9, 0.7);

vec3 getSampleForTile(vec2 currentTileID, vec2 tileCoords) {
    vec2 hashInput = currentTileID * 0.1;
    float hash1 = fract(sin(dot(hashInput, vec2(12.9898, 78.233))) * 43758.5453);
    float hash2 = fract(sin(dot(hashInput, vec2(93.9898, 47.233))) * 28571.1234);

    float randomRotation = hash1 * 6.28318530718;
    vec2 randomOffset = vec2(hash2, fract(hash1 * 7.123)) * 0.5;

    float cosR = cos(randomRotation);
    float sinR = sin(randomRotation);
    mat2 rotMatrix = mat2(cosR, -sinR, sinR, cosR);

    vec2 rotatedUV = fract(rotMatrix * tileCoords * 2.0 + randomOffset);
    vec2 tileJitter = vec2(hash1 * 0.03, hash2 * 0.03);
    rotatedUV += tileJitter;

    // The UV lookup was rotated to break up tiling, so the tangent-space normal's XY (the bump
    // direction) must be counter-rotated back, or the bump directions end up essentially random
    // per tile and average out to near-flat once blended below.
    mat2 invRotMatrix = mat2(cosR, sinR, -sinR, cosR);
    vec3 sample1 = texture(normalDetail, rotatedUV).rgb * 2.0 - 1.0;
    sample1.xy = invRotMatrix * sample1.xy;

    // Second pass, hashed from an offset tile ID so its rotation/jitter is decorrelated from the
    // first. A single per-tile rotation still leaves a visible seam at tile borders; blending in
    // an independently-rotated second sample breaks up that residual periodicity.
    vec2 hashInput2 = (currentTileID + vec2(17.0, 31.0)) * 0.1;
    float hash3 = fract(sin(dot(hashInput2, vec2(12.9898, 78.233))) * 43758.5453);
    float hash4 = fract(sin(dot(hashInput2, vec2(93.9898, 47.233))) * 28571.1234);

    float randomRotation2 = hash3 * 6.28318530718;
    vec2 randomOffset2 = vec2(hash4, fract(hash3 * 7.123)) * 0.5;

    float cosR2 = cos(randomRotation2);
    float sinR2 = sin(randomRotation2);
    mat2 rotMatrix2 = mat2(cosR2, -sinR2, sinR2, cosR2);

    vec2 rotatedUV2 = fract(rotMatrix2 * tileCoords * 2.0 + randomOffset2);
    vec2 tileJitter2 = vec2(hash3 * 0.03, hash4 * 0.03);
    rotatedUV2 += tileJitter2;

    mat2 invRotMatrix2 = mat2(cosR2, sinR2, -sinR2, cosR2);
    vec3 sample2 = texture(normalDetail, rotatedUV2).rgb * 2.0 - 1.0;
    sample2.xy = invRotMatrix2 * sample2.xy;

    return normalize(mix(sample1, sample2, 0.5));
}

vec3 getDetailSample(vec2 worldPos) {
    vec2 tileCoords = worldPos / detailWorldTileSize;

    float tileSize = 4.0;
    vec2 tileID = floor(tileCoords / tileSize);
    vec2 tileUV = fract(tileCoords / tileSize);

    return getSampleForTile(tileID, tileUV);
}

vec3 getDetailNormal(vec3 tangentSpaceNormal, mat3 TBN) {
    return normalize(TBN * tangentSpaceNormal);
}

vec3 getBlendedNormal(vec3 geometryNormal, vec3 detailNormal) {
    return normalize(mix(geometryNormal, detailNormal, 0.5));
}

 float albedoNearTileSize = 4.0; // e.g. 4.0 - crisp close-up detail
 float albedoFarTileSize = 40.0;  // e.g. 40.0 - loose tiling, less periodicity visible
 float blendNearDist = 20.0;     // e.g. 20.0
 float blendFarDist = 100.0;       // e.g. 100.0

vec3 getAlbedoColor(vec2 worldPos, float distToCamera) {
    vec3 nearAlbedo = texture(terrain_albedo, worldPos / albedoNearTileSize).rgb;
    vec3 farAlbedo  = texture(terrain_albedo, worldPos / albedoFarTileSize).rgb;

    float t = clamp((distToCamera - blendNearDist) / (blendFarDist - blendNearDist), 0.0, 1.0);
    // smoothstep instead of linear mix avoids a visible seam line at the blend boundary
    t = smoothstep(0.0, 1.0, t);

    return mix(nearAlbedo, farAlbedo, t);
}

vec3 getSpecularReflection(vec3 normal, vec3 viewDir, float grassWeight) {
    vec3 reflectDir = reflect(-lightDir, normal);
    float specAngle = max(dot(reflectDir, viewDir), 0.0);
    float specularFactor = pow(specAngle, 1.0);

    float grassSpec = 0.007;
    float dirtSpec  = 0.009;

    float specularStrength = grassSpec * grassWeight + dirtSpec * (1.0 - grassWeight);

    return lightColor * specularStrength * specularFactor;
}

vec3 getDiffuseLighting(vec3 normal) {
    float diff = max(dot(normalize(-lightDir), normal), 0.0);
    return lightColor * diff;
}

vec3 getDaylightInfusedColor(vec3 baseColor, vec3 diffuse, vec3 specular) {
    float transitionStart = 15.0;
    float transitionEnd   = -15.0;
    float t = clamp((sunPosition.y - transitionEnd) / (transitionStart - transitionEnd), 0.0, 1.0);

    vec3 dayLighting   = baseColor * (diffuse + ambientStrengthDay) + specular;
    vec3 nightLighting = baseColor * ambientStrengthNight;

    return mix(nightLighting, dayLighting, t);
}

void main() {
    lightDir.y = lightDir.y + 20.0;

    vec2 worldUV = (FragPos.xz - worldMin) / (worldMax - worldMin);

    // Macro normal + full TBN basis from the CPU/compute-generated tangent and bitangent maps
    // (compute.comp builds N, T, B as an orthonormal set with B = cross(N, T), so cross(T, B)
    // recovers N).
    vec3 T = normalize(texture(generatedTangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 B = normalize(texture(generatedBitangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 geometryNormal = normalize(cross(T, B));
    mat3 TBN = mat3(T, B, geometryNormal);

    // normalDetail is a tangent-space normal map, so run it through the TBN matrix rather than
    // treating it as albedo. Tiling is driven by FragPos directly (world-space units), not worldUV,
    // so texel density stays fixed regardless of how much terrain has streamed in.
    vec3 detailSample = getDetailSample(FragPos.xz);
    vec3 detailNormal = getDetailNormal(detailSample, TBN);
    vec3 N = getBlendedNormal(geometryNormal, detailNormal);

    vec3 baseColor = getAlbedoColor(FragPos.xz, length(FragPos - ViewPos));

    vec3 viewDir  = normalize(ViewPos - FragPos);
    vec3 diffuse  = getDiffuseLighting(N);
    vec3 specular = getSpecularReflection(N, viewDir, 0.0);

    vec3 result = getDaylightInfusedColor(baseColor, diffuse, specular);

    FragColor   = vec4(result, 1.0);
    BrightColor = vec4(0.0);
}