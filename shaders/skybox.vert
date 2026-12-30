#version 430 core

layout(location = 0) in vec3 iPos;

out vec3 vTexCoords;

uniform mat4 uViewProjNoTranslation;

void main() {
    vTexCoords = iPos;
    vec4 pos = uViewProjNoTranslation * vec4(iPos, 1.0);
    // Forces depth = 1.0 after perspective divide
    gl_Position = pos.xyww;
}
