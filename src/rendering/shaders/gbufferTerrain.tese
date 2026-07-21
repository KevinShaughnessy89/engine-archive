#version 460 core

layout(triangles, fractional_odd_spacing, ccw) in;

out vec3 FragPos;
out vec3 Normal;

uniform sampler2D textureDisplacement;
uniform sampler2D generatedNormalMap;
float displacementScale = 0.70;
float displacementMidLevel = 0.5;
float tileScale = 350.0;  // remember to sync with terrain.tese/frag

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

    vec3 preDisplacementWorldPos = (model * vec4(localPos, 1.0)).xyz;
    vec2 worldUV = (preDisplacementWorldPos.xz - worldMin) / (worldMax - worldMin);

    vec3 geometricNormal = normalize(texture(generatedNormalMap, worldUV).rgb * 2.0 - 1.0);

    float height = texture(textureDisplacement, worldUV * tileScale).r;

    vec3 displaced =
        localPos + geometricNormal * ((height - displacementMidLevel) * displacementScale);

    vec4 worldPosition = model * vec4(displaced, 1.0);
    vec4 viewPosition = view * worldPosition;

    FragPos = viewPosition.xyz;
    Normal = normalize(mat3(transpose(inverse(view * model))) * geometricNormal);

    gl_Position = projection * viewPosition;
}
