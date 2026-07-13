#version 420 core

out vec4 FragColor;
in vec2 TexCoords;
in vec3 FragPos;
in mat3 TBN;
in vec3 Normal;

uniform sampler2D textureDiffuse;
uniform sampler2D textureNormal;
uniform bool useNormalMap;
uniform vec3 lightPos;
uniform vec3 viewPos;
uniform vec3 lightColor;

float ambientStrength = 0.15;
float specularStrength = 0.003;
float shininess = 32;

void main() {
    vec4 texColor = texture(textureDiffuse, TexCoords);
    if (texColor.a < 0.5) discard;

    vec3 norm;
    if (useNormalMap) {
        vec3 normalSample = texture(textureNormal, TexCoords).rgb * 2.0 - 1.0;
        norm = normalize(TBN * normalSample);
    } else {
        norm = normalize(Normal);
    }

    vec3 lightDir = normalize(lightPos - FragPos);
    vec3 viewDir = normalize(viewPos - FragPos);
    vec3 reflectDir = reflect(-lightDir, norm);

    vec3 ambient = ambientStrength * lightColor;
    float diff = max(dot(norm, lightDir), 0.0);
    vec3 diffuse = diff * lightColor;
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    vec3 specular = spec * lightColor * specularStrength;

    vec3 lighting = ambient + diffuse + specular;
    FragColor = vec4(lighting * texColor.rgb, texColor.a);
}
