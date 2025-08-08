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
uniform sampler2D generatedNormalMap;
uniform vec3 sunPosition;
uniform vec2 worldMin;
uniform vec2 worldMax;

const int tileCount = 16;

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

// Helper function to get sample for a specific tile (defined outside main function)
vec3 getSampleForTile(vec2 currentTileID, vec2 tileCoords, uint biomeId) {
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
    vec2 rotatedUV2 = fract(rotMatrix * (tileCoords * 16.0) + randomOffset * 2.0);
    
    vec3 detail1, detail2, result;
    detail1 = texture(detailNormalDirt, rotatedUV1).xyz;
    detail2 = texture(detailNormalDirt, rotatedUV2).xyz;
    result = mix(detail1, detail2, 0.4);
  
    // Unpack and rotate back
    result = result * 2.0 - 1.0;
    mat2 invRotMatrix = mat2(cosR, sinR, -sinR, cosR);
    result.xy = invRotMatrix * result.xy;
    
    return result;
}

vec3 getDetailNormal(uint biomeId, vec2 texCoords, mat3 TBN) {
    // Calculate tile coordinates
    vec2 tileCoords = texCoords * tileCount;

    float tileSize = 4.0;
    vec2 tileID = floor(tileCoords / tileSize);
    vec2 tileUV = fract(tileCoords / tileSize); // Position within tile [0,1]
    
    // vec2 blendWeights = smoothstep(0.1, 0.9, tileUV); // Soft transition near edges
    // blendWeights = blendWeights * (1.0 - smoothstep(0.1, 0.9, 1.0 - tileUV));
    // float blendFactor = blendWeights.x * blendWeights.y;
    
    vec3 centerSample = getSampleForTile(tileID, tileCoords, biomeId);

    vec3 finalNormal = centerSample;
    
    // if (blendFactor < 0.8) {
    //     // Sample adjacent tiles for blending
    //     vec3 rightSample = getSampleForTile(tileID + vec2(1.0, 0.0), tileCoords, biomeId);
    //     vec3 topSample = getSampleForTile(tileID + vec2(0.0, 1.0), tileCoords, biomeId);
    //     vec3 cornerSample = getSampleForTile(tileID + vec2(1.0, 1.0), tileCoords, biomeId);
        
    //     // Bilinear blend based on position within tile
    //     vec3 bottomBlend = mix(centerSample, rightSample, tileUV.x);
    //     vec3 topBlend = mix(topSample, cornerSample, tileUV.x);
    //     finalNormal = mix(bottomBlend, topBlend, tileUV.y);
        
    //     // Fade between blended and center sample based on distance from edge
    //     finalNormal = mix(finalNormal, centerSample, blendFactor);
    // }
    
    // Single transform: tangent space to world space
    return normalize(TBN * finalNormal);
}

vec3 getBlendedNormal(vec3 geometryNormal, vec3 detailNormal) {
    // Reoriented normal mapping - better for blending
    return mix(geometryNormal, detailNormal, 0.5);
}

vec3 getSpecularReflection(vec3 normal, vec3 viewDir) {
    vec3 reflectDir = reflect(-lightDir, normal);
    float specAngle = max(dot(reflectDir, viewDir), 0.0);
    float specularFactor = pow(specAngle, 2); // shininess
    return lightColor * 0.1 * specularFactor; // ks 
}

vec3 getDiffuseLighting(vec3 normal) {
    float diff = max(dot(normalize(-lightDir), normal), 0.0);
    return lightColor * diff;
}

void main() {

    vec2 worldUV = (FragPos.xz - worldMin) / (worldMax - worldMin);

    vec3 generatedNormal = texture(generatedNormalMap, worldUV).xyz;
    generatedNormal = normalize(generatedNormal * 2.0 - 1);

    vec3 ambientDay = ambientStrengthDay * lightColor;
    vec3 ambientNight = ambientStrengthNight * lightColor;

    uint biomeId = getBiomeId(FragPos.xz);

    mat3 TBN = mat3(normalize(T), normalize(B), normalize(N));
    
    vec3 detailNormal = getDetailNormal(biomeId, worldUV, TBN);

    vec3 finalNormal = getBlendedNormal(generatedNormal, detailNormal);
    float detailFactor = max(dot(finalNormal, normalize(lightDir)), 0.0);

    vec3 viewDir = normalize(ViewPos - FragPos);
    vec3 diffuse = getDiffuseLighting(finalNormal);
    vec3 specular = getSpecularReflection(finalNormal, viewDir);

    vec3 baseColor = vec3(0.4, 0.3, 0.2);  // RGB values
    baseColor *= mix(1.0, detailFactor, 0.8);
    
    vec3 result = sunPosition.y > 0 ? 
        baseColor * (diffuse + ambientDay) + specular : 
        baseColor * ambientNight;

    FragColor = vec4(result, 1.0);

    BrightColor = vec4(0.0);
}
