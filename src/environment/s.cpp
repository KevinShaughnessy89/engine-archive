glm::mat4 ShaderProgram::getBillboardMatrix() {    
    return glm::mat4(
        1.0f, 0.0f, 0.0f, viewMatrix[0][3],
        0.0f, 1.0f, 0.0f, viewMatrix[1][3],
        0.0f, 0.0f, 1.0f, viewMatrix[2][3],
        viewMatrix[3][0], viewMatrix[3][1], viewMatrix[3][2], 1.0f
    );
}

Vertex Shader:

#version 420 core
layout (location = 0) in vec2 quadOffset;
layout (location = 1) in vec2 inTextureCoords;
layout (location = 2) in vec3 instancedOffset;
layout (location = 3) in float size;
layout (location = 4) in vec4 color;

out vec2 vxTextureCoords;
out vec4 particleColor;

uniform mat4 projection;
uniform mat4 billboardMatrix;

void main()
{
    vxTextureCoords = inTextureCoords;
    particleColor = color;
    vec3 instancedPosition = vec3(quadOffset * size, 0.0) + instancedOffset;
    gl_Position = projection * billboardMatrix * vec4(instancedPosition, 1.0);
}