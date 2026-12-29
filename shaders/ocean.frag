#version 430 core

in vec3 vWorldPos;
in vec2 vUV;
in float vWaveHeight;

out vec4 fColor;

uniform sampler2D uNormalMap;
uniform sampler2D uFoamMap;
uniform samplerCube uSkybox;

uniform vec3 uCameraPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uDeepColor;
uniform vec3 uScatterColor;
uniform float uSpecPower;
uniform float uSpecStrength;

void main() {
    vec3 N = normalize(texture(uNormalMap, vUV).rgb);
    vec3 V = normalize(uCameraPos - vWorldPos);
    vec3 L = normalize(uSunDir);
    vec3 H = normalize(L + V);

    // Schlick Fresnel (F0 = 0.02 for water)
    float NdotV = max(dot(N, V), 0.0);
    float fresnel = 0.02 + 0.98 * pow(1.0 - NdotV, 5.0);

    // Skybox reflection
    vec3 R = reflect(-V, N);
    R.y = max(R.y, 0.0);
    vec3 reflection = texture(uSkybox, R).rgb;

    // Directional sun specular (Blinn-Phong)
    float spec = pow(max(dot(N, H), 0.0), uSpecPower);
    vec3 sunSpec = uSunColor * spec * uSpecStrength;

    // Simple subsurface scattering
    float sss = pow(clamp(dot(V, -normalize(L + N * 0.3)), 0.0, 1.0), 3.0);
    float crestMask = clamp(vWaveHeight * 0.25 + 0.2, 0.0, 1.0);
    vec3 scatter = uScatterColor * sss * crestMask;

    // Base water color blended with sky reflection via Fresnel
    vec3 water = mix(uDeepColor + scatter, reflection, fresnel) + sunSpec;

    // Foam
    vec2 foamData = texture(uFoamMap, vUV).rg;
    float persistentFoam = foamData.r;
    float crestFoam = foamData.g;
    float foamMask = clamp(max(persistentFoam * 0.85, crestFoam), 0.0, 1.0);

    vec3 foamColor = uSunColor * 0.9;
    vec3 finalColor = mix(water, foamColor, foamMask);

    fColor = vec4(finalColor, 1.0);
}
