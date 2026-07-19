#version 460 core

layout(triangles, fractional_odd_spacing, ccw) in;

out vec3 teNormal;
out vec3 teWorldPos;
out float teViewSpaceDepth;

uniform sampler2D displacementMap;
// Same compute-baked map the fragment shader samples for shading — reused here as the
// displacement direction so the TES doesn't need its own per-vertex normal or finite-difference
// reconstruction.
uniform sampler2D generatedNormalMap;
float displacementScale = 0.2;  // Adjust this value to control the height of the displacement
float displacementMidLevel =
    0.5;  // The mid-level of the height map (0.5 for a normalized height map)
// displacementMap is a tiled texture-pack asset (same convention as textureNormal/textureRoughness/
// textureAO in the fragment shader), so it needs the same tileScale, not raw worldUV.
float tileScale = 350.0;  // remember to sync with fragment shader

uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;

uniform vec2 worldMin;
uniform vec2 worldMax;

void main() {
    vec3 p0 = gl_in[0].gl_Position.xyz;
    vec3 p1 = gl_in[1].gl_Position.xyz;
    vec3 p2 = gl_in[2].gl_Position.xyz;

    vec3 localPos = gl_TessCoord.x * p0 + gl_TessCoord.y * p1 + gl_TessCoord.z * p2;

    // Displacement is vertical-dominant, so the pre-displacement world XZ is a close enough
    // stand-in for the post-displacement UV used to look up height and normal (same convention
    // the fragment shader uses: worldUV derived from world position, not a texcoord attribute).
    vec3 preDisplacementWorldPos = (model * vec4(localPos, 1.0)).xyz;
    vec2 worldUV = (preDisplacementWorldPos.xz - worldMin) / (worldMax - worldMin);

    vec3 geometricNormal = normalize(texture(generatedNormalMap, worldUV).rgb * 2.0 - 1.0);

    float height = texture(displacementMap, worldUV * tileScale).r;

    vec3 displaced =
        localPos + geometricNormal * ((height - displacementMidLevel) * displacementScale);

    vec4 worldPosition = model * vec4(displaced, 1.0);

    teNormal = normalize(mat3(transpose(inverse(model))) * geometricNormal);
    teWorldPos = worldPosition.xyz;
    teViewSpaceDepth = -(view * worldPosition).z;

    gl_Position = projection * view * worldPosition;
}
