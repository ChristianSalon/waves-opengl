#version 430 core

in vec3 vTexCoords;
out vec4 fColor;

uniform samplerCube uSkybox;

void main() {
    fColor = texture(uSkybox, vTexCoords);
}
