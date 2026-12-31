#pragma once

#include <cmath>

#include <glm/glm.hpp>

struct OceanParams {
    // Spectrum
    int N{512};                  // Displacement map size
    float L{1000.0f};            // Patch world size (meters)
    float windAngleDeg{35.0f};   // Wind direction angle in degrees
    float windSpeed{22.0f};      // m/s
    float amplitude{0.001f};     // Phillips A
    float smallWaveCutoff{1.0f}; // Suppresses tiny waves
    unsigned int seed{4u};

    // Simulation
    float timeScale{1.0f};
    bool pauseTime{false};
    float choppiness{1.2f};
    float heightScale{1.0f};

    // Foam
    float foamBias{0.85f};    // Jacobian threshold
    float foamStrength{1.8f}; // Foam intensity
    float foamDecay{0.4f};    // Foam fade out / sec

    // Shading
    float sunElevationDeg{28.0f}; // Degrees above horizon
    float sunAzimuthDeg{130.0f};  // Compass angle
    glm::vec3 sunColor{1.00f, 0.95f, 0.85f};
    glm::vec3 deepColor{0.01f, 0.08f, 0.16f};
    glm::vec3 scatterColor{0.04f, 0.35f, 0.32f};
    float specPower{256.0f};
    float specStrength{1.8f};
    float tileScale{1.0f};

    glm::vec2 getWindDir() const {
        float rad = glm::radians(windAngleDeg);
        return glm::vec2(std::cos(rad), std::sin(rad));
    }

    glm::vec3 getSunDir() const {
        float elevation = glm::radians(sunElevationDeg);
        float azimuth = glm::radians(sunAzimuthDeg);
        return glm::normalize(glm::vec3(std::cos(elevation) * std::cos(azimuth), std::sin(elevation),
                                        std::cos(elevation) * std::sin(azimuth)));
    }
};
