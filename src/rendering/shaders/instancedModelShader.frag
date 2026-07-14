#version 420 core

out vec4 FragColor;
in vec2 TexCoords;
in vec3 FragPos;
in vec3 Normal;
in vec3 Tangent;
in vec3 Bitangent;

uniform sampler2D textureDiffuse;
uniform sampler2D textureNormal;
uniform bool useNormalMap;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 skyColorAverage;
uniform vec3 sunColor;
uniform float ambientStrength;

float specularStrength = 0.003;
float shininess = 32;

void main() {
    vec4 texColor = texture(textureDiffuse, TexCoords);
    if (texColor.a < 0.5) discard;

    vec3 N = normalize(Normal);  // local copy — this is now yours to modify
    vec3 T = normalize(Tangent);
    vec3 B = normalize(Bitangent);
    vec3 norm;
    if (useNormalMap) {
        if (!gl_FrontFacing) {
            N = -N;
            B = -B;  // flip bitangent too — keeps TBN a proper right-handed basis
        }
        mat3 TBN = mat3(T, B, N);
        vec3 normalSample = texture(textureNormal, TexCoords).rgb * 2.0 - 1.0;
        norm = normalize(TBN * normalSample);
    } else {
        norm = normalize(Normal);
    }

    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);
    vec3 albedo = texColor.rgb;

    // skyColorAverage is near-black at night by design (it's also the skybox's night color),
    // so using it directly here would double-dim the ambient term on top of nightAmbient,
    // collapsing to near-zero. Use it for hue only; ambientStrength alone controls brightness.
    vec3 ambientTint = length(skyColorAverage) > 0.0001 ? normalize(skyColorAverage) : vec3(1.0);
    vec3 ambient = ambientStrength * ambientTint * albedo;
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * sunColor * albedo;
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    vec3 specular = spec * sunColor * specularStrength;

    vec3 result = ambient + diffuse + specular;
    FragColor = vec4(result, 1.0);
}
