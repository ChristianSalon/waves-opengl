#pragma once

#include <memory>
#include <string>
#include <vector>

#include <glad/glad.h>

#include <glm/glm.hpp>

#include "ocean_params.h"

class OceanSimulation {
  public:
    const std::string SHADER_DIR = "shaders/";
    const std::vector<std::string> SKYBOX_FACES = {
        "resources/skybox/right.png", // px
        "resources/skybox/left.png",  // nx
        "resources/skybox/up.png",    // py
        "resources/skybox/down.png",  // ny
        "resources/skybox/front.png", // pz
        "resources/skybox/back.png"   // nz
    };

    OceanSimulation(std::shared_ptr<OceanParams> params);
    ~OceanSimulation();

    void initialize();
    void generateInitialSpectrum();
    void update(float simTime, float deltaTime);

    void render(const glm::mat4& viewProj, const glm::vec3& cameraPos) const;
    void renderSkybox(const glm::mat4& view, const glm::mat4& proj) const;

  protected:
    std::shared_ptr<OceanParams> m_params{nullptr};

    // Shaders
    GLuint m_h0CompShader{0};
    GLuint m_timeCompShader{0};
    GLuint m_fftCompShader{0};
    GLuint m_assembleCompShader{0};
    GLuint m_foamCompShader{0};
    GLuint m_oceanShader{0};

    // Textures
    GLuint m_h0Tex{0};               // .xy = h0(k), .zw = h0(-k)
    GLuint m_heightFreqTex{0};       // .xy = height spectrum
    GLuint m_displacementFreqTex{0}; // .xy = Dx, .zw = Dz (spectrum)
    GLuint m_pingPongTex{0};         // Scratch texture for FFT
    GLuint m_displacementTex{0};     // Final world-space displacement map (Dx, Dy, Dz)
    GLuint m_normalTex{0};           // Final world-space normal map
    GLuint m_foamTex[2]{0, 0};       // Ping-pong textures for foam

    // Ocean mesh buffers
    GLuint m_vao{0};
    GLuint m_vbo{0};
    GLuint m_ebo{0};

    // Ocean pipeline info
    int m_foamIdx{0};
    unsigned int m_indexCount{0};
    float m_baseMeshSize{1.0f};

    // Skybox
    GLuint m_skyboxShader{0};
    GLuint m_skyboxTex{0};
    GLuint m_skyboxVAO{0};
    GLuint m_skyboxVBO{0};

    GLuint createTexture2D(bool generateMipmaps = false, bool repeat = false) const;
    void createGridMesh();
    void createSkyboxMesh();
    void run2DIFFT(GLuint targetTex);

    static std::string loadFile(const std::string& path);
    static GLuint compileShader(GLenum type, const std::string& path);
    static GLuint createComputeProgram(const std::string& compPath);
    static GLuint createGraphicsProgram(const std::string& vertPath, const std::string& fragPath);
    static GLuint loadCubemap(const std::vector<std::string>& faces);
};
