#version 420 core

layout(location = 0) out vec4 FragColor;
layout(location = 1) out vec4 BrightColor;

in vec3 FragPos;
in vec2 TexCoords;
in vec3 ViewPos;

uniform sampler2D detailNormalDirt;
uniform sampler2D detailNormalGrass;
uniform sampler2D generatedNormalMap;
uniform sampler2D generatedTangentMap;
uniform sampler2D generatedBitangentMap;
uniform float globalMinHeight;
uniform float globalMaxHeight;
uniform vec3 sunPosition;
uniform vec2 worldMin;
uniform vec2 worldMax;

const int tileCount = 8;

vec3 lightDir = normalize(sunPosition);

const float ambientStrengthDay = 1.25;
const float ambientStrengthNight = 0.35;
const vec3 lightColor = vec3(1.0, 0.9, 0.7);

void getTextureBlendWeights(float elevation, float slope, vec2 worldPos,
                            out float grassWeight, out float dirtWeight, out float rockWeight,
                            out float mudWeight, out float mossWeight) {
    grassWeight = (1.0 - smoothstep(0.2, 0.7, elevation)) * (1.0 - slope);
    rockWeight  = smoothstep(0.4, 0.8, slope) + smoothstep(0.6, 0.9, elevation);
    mudWeight   = (1.0 - elevation) * (1.0 - slope);
    mossWeight  = elevation * (1.0 - slope) * 0.4;
    dirtWeight  = 1.0;

    float total = grassWeight + dirtWeight + rockWeight + mudWeight + mossWeight;
    grassWeight /= total;
    dirtWeight  /= total;
    rockWeight  /= total;
    mudWeight   /= total;
    mossWeight  /= total;

    grassWeight = pow(grassWeight, 2.0);
    dirtWeight  = pow(dirtWeight, 2.0);
    rockWeight  = pow(rockWeight, 1.5);
    mudWeight   = pow(mudWeight, 1.8);
    mossWeight  = pow(mossWeight, 1.8);

    total = grassWeight + dirtWeight + rockWeight + mudWeight + mossWeight;
    if (total > 0.0) {
        grassWeight /= total;
        dirtWeight  /= total;
        rockWeight  /= total;
        mudWeight   /= total;
        mossWeight  /= total;
    }
}

vec3 getElevationBaseColor(float grassWeight, float dirtWeight, float rockWeight,
                           float mudWeight, float mossWeight, float elevation, float slope) {
    vec3 lushGrassColor = vec3(0.38, 0.65, 0.32);
    vec3 dryGrassColor  = vec3(0.65, 0.58, 0.32);
    vec3 richDirtColor  = vec3(0.50, 0.35, 0.25);
    vec3 clayDirtColor  = vec3(0.65, 0.45, 0.32);
    vec3 darkRockColor  = vec3(0.40, 0.40, 0.38);
    vec3 lightRockColor = vec3(0.70, 0.65, 0.55);
    vec3 wetMudColor    = vec3(0.45, 0.35, 0.28);
    vec3 mossColor      = vec3(0.35, 0.55, 0.28);

    float grassHealth = smoothstep(0.8, 0.2, elevation) * smoothstep(0.7, 0.1, slope);
    vec3 grassColor = mix(dryGrassColor, lushGrassColor, grassHealth);

    float clayiness = smoothstep(0.2, 0.5, elevation);
    vec3 dirtColor = mix(richDirtColor, clayDirtColor, clayiness);

    float rockLightness = smoothstep(0.4, 0.8, elevation);
    vec3 rockColor = mix(darkRockColor, lightRockColor, rockLightness);

    return grassColor * grassWeight +
           dirtColor  * dirtWeight +
           rockColor  * rockWeight +
           wetMudColor * mudWeight +
           mossColor * mossWeight;
}

vec3 getSampleForTile(vec2 currentTileID, vec2 tileCoords, vec3 N) {
    vec2 hashInput = currentTileID * 0.1;
    float hash1 = fract(sin(dot(hashInput, vec2(12.9898, 78.233))) * 43758.5453);
    float hash2 = fract(sin(dot(hashInput, vec2(93.9898, 47.233))) * 28571.1234);

    float randomRotation = hash1 * 6.28318530718;
    vec2 randomOffset = vec2(hash2, fract(hash1 * 7.123)) * 0.5;

    float cosR = cos(randomRotation);
    float sinR = sin(randomRotation);
    mat2 rotMatrix = mat2(cosR, -sinR, sinR, cosR);

    vec2 rotatedUV1 = fract(rotMatrix * tileCoords * 2.0 + randomOffset);
    vec2 tileJitter1 = vec2(hash1 * 0.03, hash2 * 0.03);
    rotatedUV1 += tileJitter1;

    vec3 grassSample = texture(detailNormalGrass, rotatedUV1).xyz;
    vec3 dirtSample  = texture(detailNormalDirt,  rotatedUV1).xyz;

    float slope = dot(normalize(N), vec3(0,1,0));
    float elevation = (FragPos.y - globalMinHeight) / (globalMaxHeight - globalMinHeight);

    float grassWeight = smoothstep(0.0, 0.3, 1.0 - slope) * (1.0 - smoothstep(0.2, 0.5, elevation));
    float dirtWeight  = 1.0 - grassWeight;

    vec3 blendedNormal = grassSample * grassWeight + dirtSample * dirtWeight;
    blendedNormal = blendedNormal * 2.0 - 1.0;

    mat2 invRotMatrix = mat2(cosR, sinR, -sinR, cosR);
    blendedNormal.xy = invRotMatrix * blendedNormal.xy;

    return normalize(blendedNormal);
}

vec3 getDetailNormal(vec2 texCoords, mat3 TBN, vec3 N) {
    vec2 tileCoords = texCoords * tileCount;

    float tileSize = 4.0;
    vec2 tileID = floor(tileCoords / tileSize);
    vec2 tileUV = fract(tileCoords / tileSize);

    vec3 centerSample = getSampleForTile(tileID, tileUV, N);

    return normalize(TBN * centerSample);
}

vec3 getBlendedNormal(vec3 geometryNormal, vec3 detailNormal) {
    return mix(geometryNormal, detailNormal, 0.5);
}

vec3 getSpecularReflection(vec3 normal, vec3 viewDir, float grassWeight, float rockWeight, float mudWeight) {
    vec3 reflectDir = reflect(-lightDir, normal);
    float specAngle = max(dot(reflectDir, viewDir), 0.0);
    float specularFactor = pow(specAngle, 1.0);

    float grassSpec = 0.007;
    float dirtSpec  = 0.009;
    float rockSpec  = 0.0185;
    float mudSpec   = 0.03;

    float specularStrength = grassSpec * grassWeight +
                             dirtSpec * (1.0 - grassWeight - rockWeight - mudWeight) +
                             rockSpec * rockWeight +
                             mudSpec * mudWeight;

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

    vec3 N = texture(generatedNormalMap,    worldUV).rgb * 2.0 - 1.0;
    vec3 T = texture(generatedTangentMap,   worldUV).rgb * 2.0 - 1.0;
    vec3 B = texture(generatedBitangentMap, worldUV).rgb * 2.0 - 1.0;

    mat3 TBN = mat3(T, B, N);

    float slope     = 1.0 - dot(normalize(N), vec3(0,1,0));
    float elevation = (FragPos.y - globalMinHeight) / (globalMaxHeight - globalMinHeight);

    float grassWeight, dirtWeight, rockWeight, mudWeight, mossWeight;
    getTextureBlendWeights(elevation, slope, FragPos.xz, grassWeight, dirtWeight, rockWeight, mudWeight, mossWeight);

    vec3 detailNormal = getDetailNormal(worldUV, TBN, N);
    vec3 finalNormal  = getBlendedNormal(N, detailNormal);

    vec3 viewDir  = normalize(ViewPos - FragPos);
    vec3 diffuse  = getDiffuseLighting(finalNormal);
    vec3 specular = getSpecularReflection(finalNormal, viewDir, grassWeight, rockWeight, mudWeight);

    vec3 baseColor = getElevationBaseColor(grassWeight, dirtWeight, rockWeight,
                                           mudWeight, mossWeight, elevation, slope);

    vec3 result = getDaylightInfusedColor(baseColor, diffuse, specular);

    FragColor   = vec4(result, 1.0);
    BrightColor = vec4(0.0);
}