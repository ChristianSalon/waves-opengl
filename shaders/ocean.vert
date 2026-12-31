#version 430 core

layout(location = 0) in vec3 iPos;
layout(location = 1) in vec2 iUV;

uniform sampler2D uDisplacementMap;
uniform vec3 uCameraPos;
uniform mat4 uViewProj;
uniform float uTileScale;
uniform float uMeshScale;

out vec3 vWorldPos;
out vec2 vUV;
out float vWaveHeight;

void main() {
    vUV = iUV * uTileScale;

    vec3 displacement = texture(uDisplacementMap, vUV).xyz;
    vec3 basePos = vec3(iPos.x * uMeshScale, 0.0, iPos.z * uMeshScale);
    vWorldPos = basePos + displacement;
    vWaveHeight = displacement.y;

    gl_Position = uViewProj * vec4(vWorldPos, 1.0);
}
