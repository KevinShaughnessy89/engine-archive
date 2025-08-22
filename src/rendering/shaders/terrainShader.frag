#version 420 core

layout(location = 0) out vec4 FragColor;      // Final scene color
layout(location = 1) out vec4 BrightColor;    // Only emissive parts

in vec3 FragPos; // world-space position
in vec2 TexCoords;
in vec3 ViewPos;

uniform usampler2D biomeTexture;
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

const int tileCount = 20;

vec3 lightDir = normalize(sunPosition);

const float ambientStrengthDay = 3.5;
const float ambientStrengthNight = 2.80;

const float minHeight = 0.0;
const float maxHeight = 40.0;

const vec3 lightColor = vec3(1.0, 0.9, 0.7);

uint getBiomeId(vec2 worldXZ) {
    ivec2 position = ivec2(floor(worldXZ));
    return texelFetch(biomeTexture, position, 0).r;
}

void getTextureBlendWeights(float elevation, float slope, vec2 worldPos, 
                           out float grassWeight, out float dirtWeight, out float rockWeight, 
                           out float mudWeight, out float mossWeight) {
    
    // Base distributions
    grassWeight = (1.0 - smoothstep(0.2, 0.7, elevation)) * (1.0 - slope);
    rockWeight  = smoothstep(0.4, 0.8, slope) + smoothstep(0.6, 0.9, elevation);
    mudWeight   = (1.0 - elevation) * (1.0 - slope);
    mossWeight  = elevation * (1.0 - slope) * 0.4;
    dirtWeight  = 1.0;

    // Normalize
    float total = grassWeight + dirtWeight + rockWeight + mudWeight + mossWeight;
    grassWeight /= total;
    dirtWeight  /= total;
    rockWeight  /= total;
    mudWeight   /= total;
    mossWeight  /= total;

    // Harden weights for sharper material contrast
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
    vec3 lushGrassColor = vec3(0.12, 0.18, 0.08);
    vec3 dryGrassColor  = vec3(0.22, 0.20, 0.12);
    vec3 richDirtColor  = vec3(0.18, 0.12, 0.08);
    vec3 clayDirtColor  = vec3(0.25, 0.15, 0.10);
    vec3 darkRockColor  = vec3(0.15, 0.15, 0.14);
    vec3 lightRockColor = vec3(0.28, 0.26, 0.22);
    vec3 wetMudColor    = vec3(0.10, 0.08, 0.06);
    vec3 mossColor      = vec3(0.08, 0.15, 0.06);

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


// Helper function to get sample for a specific tile (defined outside main function)
vec3 getSampleForTile(vec2 currentTileID, vec2 tileCoords, uint biomeId, vec3 N) {
    // Generate hash for this tile
    vec2 hashInput = currentTileID * 0.1;
    float hash1 = fract(sin(dot(hashInput, vec2(12.9898, 78.233))) * 43758.5453);
    float hash2 = fract(sin(dot(hashInput, vec2(93.9898, 47.233))) * 28571.1234);
    
    float randomRotation = hash1 * 6.28318530718;
    vec2 randomOffset = vec2(hash2, fract(hash1 * 7.123)) * 0.5;
    
    float cosR = cos(randomRotation);
    float sinR = sin(randomRotation);
    mat2 rotMatrix = mat2(cosR, -sinR, sinR, cosR);
    
    vec2 rotatedUV1 = fract(rotMatrix * (tileCoords * 4.0) + randomOffset);
    vec2 rotatedUV2 = fract(rotMatrix * (tileCoords * 8.0) + randomOffset * 2.0);
    vec2 rotatedUV3 = fract(rotMatrix * (tileCoords * 16.0) + randomOffset * 1.5); // new sample

    vec2 tileJitter = vec2(hash1 * 0.05, hash2 * 0.05);  // tiny offset
    rotatedUV1 += tileJitter;
    rotatedUV2 += tileJitter;
    rotatedUV3 += tileJitter;
    
    // Sample each normal map with three rotated UVs
    vec3 grassSample = (texture(detailNormalGrass, rotatedUV1).xyz +
                        texture(detailNormalGrass, rotatedUV2).xyz +
                        texture(detailNormalGrass, rotatedUV3).xyz) / 3.0;

    vec3 dirtSample  = (texture(detailNormalDirt, rotatedUV1).xyz +
                        texture(detailNormalDirt, rotatedUV2).xyz +
                        texture(detailNormalDirt, rotatedUV3).xyz) / 3.0;

    // Compute slope/height weights
    float slope = dot(normalize(N), vec3(0,1,0)); // 1 = flat
    float elevation = (FragPos.y - globalMinHeight) / (globalMaxHeight - globalMinHeight);

    float grassWeight = smoothstep(0.0, 0.3, 1.0 - slope) * (1.0 - smoothstep(0.2, 0.5, elevation));
    float dirtWeight  = 1.0 - grassWeight;

    // Blend textures by weight
    vec3 blendedNormal = grassSample * grassWeight + dirtSample * dirtWeight;

    // Unpack from [0,1] → [-1,1] before rotation
    blendedNormal = blendedNormal * 2.0 - 1.0;

    // Rotate XY back
    mat2 invRotMatrix = mat2(cosR, sinR, -sinR, cosR);
    blendedNormal.xy = invRotMatrix * blendedNormal.xy;

    vec3 finalNormal = normalize(blendedNormal);

    return finalNormal;
}

vec3 getDetailNormal(uint biomeId, vec2 texCoords, mat3 TBN, vec3 N) {
    // Calculate tile coordinates
    vec2 tileCoords = texCoords * tileCount;

    float tileSize = 4.0;
    vec2 tileID = floor(tileCoords / tileSize);
    vec2 tileUV = fract(tileCoords / tileSize); // Position within tile [0,1]
    
    vec3 centerSample = getSampleForTile(tileID, tileCoords, biomeId, N);

    vec3 finalNormal = centerSample;

    // Single transform: tangent space to world space
    return normalize(TBN * finalNormal);
}

vec3 getBlendedNormal(vec3 geometryNormal, vec3 detailNormal) {
    // Reoriented normal mapping - better for blending
    return mix(geometryNormal, detailNormal, 0.5);
}

vec3 getSpecularReflection(vec3 normal, vec3 viewDir, float grassWeight, float rockWeight, float mudWeight) {
    // Natural materials are barely specular, but vary by type
    vec3 reflectDir = reflect(-lightDir, normal);
    float specAngle = max(dot(reflectDir, viewDir), 0.0);
    
    // Different shininess for different materials
    float grassShininess = 1.5;  // Almost no reflection
    float dirtShininess = 2.0;   // Slightly more
    float rockShininess = 4.0;   // Rocks can be slightly shinier
    float mudShininess = 8.0;    // Wet surfaces are more reflective
    
    float shininess = grassShininess * grassWeight + 
                     dirtShininess * (1.0 - grassWeight - rockWeight - mudWeight) + 
                     rockShininess * rockWeight + 
                     mudShininess * mudWeight;
    
    float specularFactor = pow(specAngle, shininess);
    
    // Different specular strengths
    float grassSpec = 0.001;
    float dirtSpec = 0.002;
    float rockSpec = 0.008;
    float mudSpec = 0.02;  // Wet mud is more reflective
    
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


void main() {

    vec2 worldUV = (FragPos.xz - worldMin) / (worldMax - worldMin);

    vec3 ambientDay = ambientStrengthDay * lightColor;
    vec3 ambientNight = ambientStrengthNight * lightColor;

    uint biomeId = getBiomeId(FragPos.xz);

    // Assume you have worldUV for the fragment
    vec3 N = texture(generatedNormalMap, worldUV).rgb * 2.0 - 1.0;      // unpack from [0,1] to [-1,1]
    vec3 T = texture(generatedTangentMap, worldUV).rgb * 2.0 - 1.0;     // same unpack
    vec3 B = texture(generatedBitangentMap, worldUV).rgb * 2.0 - 1.0;   // same unpack

    mat3 TBN = mat3(T, B, N);

    float grassWeight, dirtWeight, rockWeight, mudWeight, mossWeight;

    float slope = 1.0 - dot(normalize(N), vec3(0,1,0));
    float elevation = (FragPos.y - globalMinHeight) / (globalMaxHeight - globalMinHeight);
    
    getTextureBlendWeights(elevation, slope, FragPos.xz, grassWeight, dirtWeight, rockWeight, mudWeight, mossWeight);
    
    vec3 detailNormal = getDetailNormal(biomeId, worldUV, TBN, N);

    vec3 finalNormal = getBlendedNormal(N, detailNormal);
    float detailFactor = max(dot(finalNormal, normalize(lightDir)), 0.0);

    vec3 viewDir = normalize(ViewPos - FragPos);
    vec3 diffuse = getDiffuseLighting(finalNormal);
    vec3 specular = getSpecularReflection(finalNormal, viewDir, grassWeight, rockWeight, mudWeight);

    vec3 baseColor = getElevationBaseColor(grassWeight, dirtWeight, rockWeight, 
                                          mudWeight, mossWeight, elevation, slope);

    vec3 result = sunPosition.y > 0 ? 
        baseColor * (diffuse + ambientDay) + specular : 
        baseColor * ambientNight;

    FragColor = vec4(result, 1.0);

    BrightColor = vec4(0.0);
}
