#version 420 core

layout(location = 0) in vec3 position;  // quad-local, already scaled to boundingRadius
layout(location = 1) in vec2 inTexCoords;
layout(location = 2) in vec3 instancePosition;
layout(location = 3) in float size;
layout(location = 4) in vec3 color;

uniform mat4 view;
uniform mat4 projection;
uniform vec3 viewPos;

out vec2 TexCoords;
flat out vec3 InstancePos;
out vec3 TintColor;
// The card has no real surface normal (it's a flat billboard), so the camera-facing direction
// stands in for it -- close enough for hemispheric ambient/sun tinting to match the real tree.
out vec3 Normal;

void main() {
    // Cylindrical billboard: rotate only around world-up so the card stays upright.
    vec3 toCamera = viewPos - instancePosition;
    toCamera.y = 0.0;
    float distXZ = length(toCamera);
    // Guard the degenerate case where the camera sits directly above/below the instance.
    vec3 forward = distXZ > 0.0001 ? toCamera / distXZ : vec3(0.0, 0.0, 1.0);

    vec3 up = vec3(0.0, 1.0, 0.0);
    vec3 right = normalize(cross(up, forward));

    vec3 worldPosition = instancePosition + right * position.x * size + up * position.y * size;

    TexCoords = inTexCoords;
    InstancePos = instancePosition;
    TintColor = color;
    Normal = forward;

    gl_Position = projection * view * vec4(worldPosition, 1.0);
}
