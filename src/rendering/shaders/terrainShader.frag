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

const int tileCount = 100;

vec3 lightDir = normalize(sunPosition);

const float ambientStrengthDay = 1.25;
const float ambientStrengthNight = 0.35;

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
    vec3 lushGrassColor = vec3(0.38, 0.65, 0.32);   // bright lush green
    vec3 dryGrassColor  = vec3(0.65, 0.58, 0.32);   // warm yellow-brown
    vec3 richDirtColor  = vec3(0.50, 0.35, 0.25);   // medium brown
    vec3 clayDirtColor  = vec3(0.65, 0.45, 0.32);   // lighter clay
    vec3 darkRockColor  = vec3(0.40, 0.40, 0.38);   // dark gray
    vec3 lightRockColor = vec3(0.70, 0.65, 0.55);   // bright rock
    vec3 wetMudColor    = vec3(0.45, 0.35, 0.28);   // rich damp mud
    vec3 mossColor      = vec3(0.35, 0.55, 0.28);   // vibrant moss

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
    // --- Per-tile hash for rotation / offset ---
    vec2 hashInput = currentTileID * 0.1;
    float hash1 = fract(sin(dot(hashInput, vec2(12.9898, 78.233))) * 43758.5453);
    float hash2 = fract(sin(dot(hashInput, vec2(93.9898, 47.233))) * 28571.1234);

    float randomRotation = hash1 * 6.28318530718; // 0..2pi
    vec2 randomOffset = vec2(hash2, fract(hash1 * 7.123)) * 0.5;

    float cosR = cos(randomRotation);
    float sinR = sin(randomRotation);
    mat2 rotMatrix = mat2(cosR, -sinR, sinR, cosR);

    // --- First rotation + jitter ---
    vec2 rotatedUV1 = fract(rotMatrix * tileCoords * 2.0 + randomOffset);
    vec2 tileJitter1 = vec2(hash1 * 0.03, hash2 * 0.03);
    rotatedUV1 += tileJitter1;

    // --- Second rotation + slightly different jitter ---
    float angle2 = hash2 * 6.2831; // random rotation based on another hash
    mat2 rotMatrix2 = mat2(cos(angle2), -sin(angle2),
                        sin(angle2),  cos(angle2));
    vec2 rotatedUV2 = fract(rotMatrix2 * tileCoords * 4.0 + randomOffset);

    // --- Sample detail normals for both rotations ---
    vec3 grassSample1 = texture(detailNormalGrass, rotatedUV1).xyz;
    vec3 grassSample2 = texture(detailNormalGrass, rotatedUV2).xyz;

    vec3 dirtSample1  = texture(detailNormalDirt, rotatedUV1).xyz;
    vec3 dirtSample2  = texture(detailNormalDirt, rotatedUV2).xyz;

    // --- Mix/blend the two rotations (50/50 for now) ---
    vec3 grassSample = mix(grassSample1, grassSample2, 0.5);
    vec3 dirtSample  = mix(dirtSample1,  dirtSample2,  0.5);

    // --- Slope / elevation weighting ---
    float slope = dot(normalize(N), vec3(0,1,0));
    float elevation = (FragPos.y - globalMinHeight) / (globalMaxHeight - globalMinHeight);

    float grassWeight = smoothstep(0.0, 0.3, 1.0 - slope) * (1.0 - smoothstep(0.2, 0.5, elevation));
    float dirtWeight  = 1.0 - grassWeight;

    // --- Blend samples by weight ---
    vec3 blendedNormal = grassSample * grassWeight + dirtSample * dirtWeight;

    // --- Unpack from [0,1] → [-1,1] before rotation ---
    blendedNormal = blendedNormal * 2.0 - 1.0;

    // --- Rotate back to world space ---
    mat2 invRotMatrix = mat2(cosR, sinR, -sinR, cosR);
    blendedNormal.xy = invRotMatrix * blendedNormal.xy;

    return normalize(blendedNormal);
}

vec3 getDetailNormal(uint biomeId, vec2 texCoords, mat3 TBN, vec3 N) {
    // Calculate tile coordinates
    vec2 tileCoords = texCoords * tileCount;

    float tileSize = 4.0;
    vec2 tileID = floor(tileCoords / tileSize);
    vec2 tileUV = fract(tileCoords / tileSize); // Position within tile [0,1]
    
    vec3 centerSample = getSampleForTile(tileID, tileUV, biomeId, N);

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
    
    float specularFactor = pow(specAngle, 1.0); // broad lobe

    // Specular strengths (subtle, very matte)
    float grassSpec = 0.007;  
    float dirtSpec  = 0.009;
    float rockSpec  = 0.0185;
    float mudSpec   = 0.03;   // still highest, but restrained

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
    // Define a transition range (sun height values where the mix happens)
    float transitionStart = 15.0;  // start fading to night
    float transitionEnd   = -15.0; // fully night

    // Compute a smooth factor in [0,1] for blending
    float t = clamp((sunPosition.y - transitionEnd) / (transitionStart - transitionEnd), 0.0, 1.0);

    // Interpolate between night and day
    vec3 dayLighting   = baseColor * (diffuse + ambientStrengthDay) + specular;
    vec3 nightLighting = baseColor * ambientStrengthNight;

    return mix(nightLighting, dayLighting, t);
}


void main() {
    lightDir.y = lightDir.y + 20.0;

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

    vec3 viewDir = normalize(ViewPos - FragPos);
    vec3 diffuse = getDiffuseLighting(finalNormal);
    vec3 specular = getSpecularReflection(finalNormal, viewDir, grassWeight, rockWeight, mudWeight);

    vec3 baseColor = getElevationBaseColor(grassWeight, dirtWeight, rockWeight, 
                                          mudWeight, mossWeight, elevation, slope);

    vec3 result = getDaylightInfusedColor(baseColor, diffuse, specular);

    FragColor = vec4(result, 1.0);

    BrightColor = vec4(0.0);
}
