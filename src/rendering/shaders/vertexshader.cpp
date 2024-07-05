#version 420 core

layout (location = 0) in vec3 position;
layout (location = 1) in vec3 normal;
layout (location = 2) in vec2 inTexCoords;

out vec2 texCoords;
out vec3 lightingNormal;
out vec3 fragmentPosition;


uniform mat4 model;
uniform mat4 view;
uniform mat4 projection;
uniform mat3 inverseTranspose;

void main() {
	// TEXTURE
	texCoords = inTexCoords;
	// LIGHTING
	lightingNormal = inverseTranspose * normal;
	fragmentPosition = vec3( model * vec4( position, 1.0 ));
	// POSITION
	gl_Position = projection * view * model * vec4(position, 1.0f);
}
