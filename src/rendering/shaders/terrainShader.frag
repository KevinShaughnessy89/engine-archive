#version 420 core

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

vec3 lightDir = normalize(sunPosition);

const float ambientStrengthDay = 1.0;
const float ambientStrengthNight = .65;
const vec3 lightColor = vec3(1.0, 0.9, 0.7);

vec3 getSampleForTile(vec2 currentTileID, vec2 tileCoords) {

    // Derivatives of the pre-rotation coordinate — smooth, no per-tile discontinuity.
    vec2 dTileCoordsX = dFdx(tileCoords);
    vec2 dTileCoordsY = dFdy(tileCoords);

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

    // Rotate+scale the derivative the same way we rotated+scaled the coordinate.
    // (Jitter/offset are constants per-tile, so they contribute zero to the derivative;
    // fract() is piecewise-identity so its derivative is the same as the argument's,
    // except at the wrap boundary itself, which we're not trying to fix here.)
    vec2 dRotUVx = rotMatrix * dTileCoordsX * 2.0;
    vec2 dRotUVy = rotMatrix * dTileCoordsY * 2.0;

    mat2 invRotMatrix = mat2(cosR, sinR, -sinR, cosR);
    vec3 sample1 = textureGrad(normalDetail, rotatedUV, dRotUVx, dRotUVy).rgb * 2.0 - 1.0;
    sample1.xy = invRotMatrix * sample1.xy;

    return normalize(sample1);
}

float detailWorldTileSize = 20.0;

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

 float albedoNearTileSize = 20.0; // e.g. 4.0 - crisp close-up detail
 float albedoFarTileSize = 200.0;  // e.g. 40.0 - loose tiling, less periodicity visible
 float blendNearDist = 10.0;     // e.g. 20.0
 float blendFarDist = 20.0;       // e.g. 100.0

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
    return shadow / 9.0; // averaged over the 3x3 neighborhood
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
    vec2 worldUV = (FragPos.xz - worldMin) / (worldMax - worldMin);

    // Macro normal + full TBN basis, all sampled directly from the compute-generated maps
    // (compute.comp builds N, T, B as an orthonormal set).
    vec3 T = normalize(texture(generatedTangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 B = normalize(texture(generatedBitangentMap, worldUV).rgb * 2.0 - 1.0);
    vec3 geometryNormal = normalize(texture(generatedNormalMap, worldUV).rgb * 2.0 - 1.0);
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

    // Ambient represents indirect/sky light and shouldn't be shadowed, so the factor is applied
    // to diffuse/specular only, before getDaylightInfusedColor mixes in ambientStrengthDay.
    float shadow = calculateShadow(FragPos, N);
    diffuse  *= shadow;
    specular *= shadow;

    vec3 result = getDaylightInfusedColor(baseColor, diffuse, specular);

    FragColor   = vec4(result, 1.0);
    BrightColor = vec4(0.0);
}