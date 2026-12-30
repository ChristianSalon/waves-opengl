
#include "simulation.h"

#include <cmath>
#include <fstream>
#include <iostream>
#include <sstream>
#include <utility>

#include <glm/gtc/type_ptr.hpp>
#include <stb_image.h>

OceanSimulation::OceanSimulation(std::shared_ptr<OceanParams> params) : m_params{params} {}

OceanSimulation::~OceanSimulation() {
    glDeleteProgram(m_h0CompShader);
    glDeleteProgram(m_timeCompShader);
    glDeleteProgram(m_fftCompShader);
    glDeleteProgram(m_assembleCompShader);
    glDeleteProgram(m_foamCompShader);
    glDeleteProgram(m_oceanShader);

    GLuint textures[] = {m_h0Tex,           m_heightFreqTex, m_displacementFreqTex, m_pingPongTex,
                         m_displacementTex, m_normalTex,     m_foamTex[0],          m_foamTex[1]};
    glDeleteTextures(8, textures);

    glDeleteBuffers(1, &m_vbo);
    glDeleteBuffers(1, &m_ebo);
    glDeleteVertexArrays(1, &m_vao);

    glDeleteProgram(m_skyboxShader);
    glDeleteTextures(1, &m_skyboxTex);
    glDeleteBuffers(1, &m_skyboxVBO);
    glDeleteVertexArrays(1, &m_skyboxVAO);
}

void OceanSimulation::initialize() {
    m_h0CompShader = createComputeProgram(SHADER_DIR + "initial_spectrum.comp");
    m_timeCompShader = createComputeProgram(SHADER_DIR + "time_spectrum.comp");
    m_fftCompShader = createComputeProgram(SHADER_DIR + "fft.comp");
    m_assembleCompShader = createComputeProgram(SHADER_DIR + "assemble.comp");
    m_foamCompShader = createComputeProgram(SHADER_DIR + "foam.comp");
    m_oceanShader = createGraphicsProgram(SHADER_DIR + "ocean.vert", SHADER_DIR + "ocean.frag");

    m_h0Tex = createTexture2D(false, false);
    m_heightFreqTex = createTexture2D(false, false);
    m_displacementFreqTex = createTexture2D(false, false);
    m_pingPongTex = createTexture2D(false, false);
    m_displacementTex = createTexture2D(false, true); // Repeat for seamless tiling
    m_normalTex = createTexture2D(true, true);        // Mipmaps + repeat to prevent aliasing
    m_foamTex[0] = createTexture2D(false, true);
    m_foamTex[1] = createTexture2D(false, true);

    createGridMesh();

    m_skyboxShader = createGraphicsProgram(SHADER_DIR + "skybox.vert", SHADER_DIR + "skybox.frag");
    m_skyboxTex = loadCubemap(SKYBOX_FACES);

    createSkyboxMesh();
}

GLuint OceanSimulation::createTexture2D(bool generateMipmaps, bool repeat) const {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_2D, tex);
    glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA32F, m_params->N, m_params->N, 0, GL_RGBA, GL_FLOAT, nullptr);

    GLint wrap = repeat ? GL_REPEAT : GL_CLAMP_TO_EDGE;
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, wrap);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, generateMipmaps ? GL_LINEAR_MIPMAP_LINEAR : GL_LINEAR);

    if (generateMipmaps) {
        glGenerateMipmap(GL_TEXTURE_2D);
    }

    return tex;
}

void OceanSimulation::createGridMesh() {
    std::vector<float> vertices;
    std::vector<unsigned int> indices;

    const int verticesPerSide = m_params->N + 1;
    // x, y, z, u, v
    vertices.reserve(verticesPerSide * verticesPerSide * 5);

    const float meshSize = m_params->L * m_params->tileScale;
    const float halfSize = meshSize * 0.5f;

    for (int z = 0; z < verticesPerSide; z++) {
        float v = static_cast<float>(z) / static_cast<float>(m_params->N); // [0, 1]
        float posZ = -halfSize + v * meshSize;                             // [-N/2, N/2]

        for (int x = 0; x < verticesPerSide; ++x) {
            float u = static_cast<float>(x) / static_cast<float>(m_params->N); // [0, 1]
            float posX = -halfSize + u * meshSize;                             // [-N/2, N/2]

            vertices.push_back(posX);
            vertices.push_back(0.0f);
            vertices.push_back(posZ);
            vertices.push_back(u);
            vertices.push_back(v);
        }
    }

    for (int z = 0; z < m_params->N; ++z) {
        for (int x = 0; x < m_params->N; ++x) {
            unsigned int topLeft = z * verticesPerSide + x;
            unsigned int topRight = topLeft + 1;
            unsigned int bottomLeft = (z + 1) * verticesPerSide + x;
            unsigned int bottomRight = bottomLeft + 1;

            indices.push_back(topLeft);
            indices.push_back(bottomLeft);
            indices.push_back(topRight);

            indices.push_back(topRight);
            indices.push_back(bottomLeft);
            indices.push_back(bottomRight);
        }
    }

    m_indexCount = static_cast<unsigned int>(indices.size());

    glGenVertexArrays(1, &m_vao);
    glGenBuffers(1, &m_vbo);
    glGenBuffers(1, &m_ebo);

    glBindVertexArray(m_vao);

    glBindBuffer(GL_ARRAY_BUFFER, m_vbo);
    glBufferData(GL_ARRAY_BUFFER, vertices.size() * sizeof(float), vertices.data(), GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, m_ebo);
    glBufferData(GL_ELEMENT_ARRAY_BUFFER, indices.size() * sizeof(unsigned int), indices.data(), GL_STATIC_DRAW);

    // layout(location = 0) in vec3 aPos;
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)0);

    // layout(location = 1) in vec2 aUV;
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(1, 2, GL_FLOAT, GL_FALSE, 5 * sizeof(float), (void*)(3 * sizeof(float)));

    glBindVertexArray(0);
}

void OceanSimulation::generateInitialSpectrum() {
    glm::vec2 w = m_params->getWindDir();

    glUseProgram(m_h0CompShader);

    glUniform1i(glGetUniformLocation(m_h0CompShader, "uN"), m_params->N);
    glUniform1f(glGetUniformLocation(m_h0CompShader, "uL"), m_params->L);
    glUniform2f(glGetUniformLocation(m_h0CompShader, "uWindDir"), w.x, w.y);
    glUniform1f(glGetUniformLocation(m_h0CompShader, "uWindSpeed"), m_params->windSpeed);
    glUniform1f(glGetUniformLocation(m_h0CompShader, "uAmplitude"), m_params->amplitude);
    glUniform1f(glGetUniformLocation(m_h0CompShader, "uSmallWaveCutoff"), m_params->smallWaveCutoff);
    glUniform1ui(glGetUniformLocation(m_h0CompShader, "uSeed"), m_params->seed);

    glBindImageTexture(0, m_h0Tex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

    GLuint gridDim = (m_params->N + 15) / 16;
    glDispatchCompute(gridDim, gridDim, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);
}

void OceanSimulation::run2DIFFT(GLuint targetTex) {
    glUseProgram(m_fftCompShader);
    glUniform1i(glGetUniformLocation(m_fftCompShader, "uN"), m_params->N);
    glUniform1i(glGetUniformLocation(m_fftCompShader, "uInverse"), 1);

    const int stages = static_cast<int>(std::log2(m_params->N));
    GLuint src = targetTex;
    GLuint dst = m_pingPongTex;

    for (int dir = 0; dir <= 1; dir++) {
        glUniform1i(glGetUniformLocation(m_fftCompShader, "uDirection"), dir);

        GLuint groupsX = (dir == 0) ? ((m_params->N / 2) + 15) / 16 : (m_params->N + 15) / 16;
        GLuint groupsY = (dir == 0) ? (m_params->N + 15) / 16 : ((m_params->N / 2) + 15) / 16;

        for (int s = 0; s < stages; s++) {
            glUniform1i(glGetUniformLocation(m_fftCompShader, "uSubseqLen"), 1 << s);

            glBindImageTexture(0, src, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
            glBindImageTexture(1, dst, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

            glDispatchCompute(groupsX, groupsY, 1);
            glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

            std::swap(src, dst);
        }
    }

    // Result is in targetTex
}

void OceanSimulation::update(float simTime, float deltaTime) {
    GLuint gridDim = (m_params->N + 15) / 16;

    // Simulation step
    glUseProgram(m_timeCompShader);
    glUniform1i(glGetUniformLocation(m_timeCompShader, "uN"), m_params->N);
    glUniform1f(glGetUniformLocation(m_timeCompShader, "uL"), m_params->L);
    glUniform1f(glGetUniformLocation(m_timeCompShader, "uTime"), simTime);

    glBindImageTexture(0, m_h0Tex, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, m_heightFreqTex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(2, m_displacementFreqTex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

    glDispatchCompute(gridDim, gridDim, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT);

    // 2D separable IFFT
    run2DIFFT(m_heightFreqTex);
    run2DIFFT(m_displacementFreqTex);

    // Assemble displacement and normal maps
    glUseProgram(m_assembleCompShader);
    glUniform1i(glGetUniformLocation(m_assembleCompShader, "uN"), m_params->N);
    glUniform1f(glGetUniformLocation(m_assembleCompShader, "uL"), m_params->L);
    glUniform1f(glGetUniformLocation(m_assembleCompShader, "uChoppiness"), m_params->choppiness);
    glUniform1f(glGetUniformLocation(m_assembleCompShader, "uHeightScale"), m_params->heightScale);

    glBindImageTexture(0, m_heightFreqTex, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, m_displacementFreqTex, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(2, m_displacementTex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);
    glBindImageTexture(3, m_normalTex, 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

    glDispatchCompute(gridDim, gridDim, 1);
    glMemoryBarrier(GL_SHADER_IMAGE_ACCESS_BARRIER_BIT | GL_TEXTURE_UPDATE_BARRIER_BIT);

    // Jacobian and persistent foam
    int prevIdx = m_foamIdx;
    int currIdx = 1 - m_foamIdx;

    glUseProgram(m_foamCompShader);
    glUniform1i(glGetUniformLocation(m_foamCompShader, "uN"), m_params->N);
    glUniform1f(glGetUniformLocation(m_foamCompShader, "uL"), m_params->L);
    glUniform1f(glGetUniformLocation(m_foamCompShader, "uDeltaTime"), deltaTime);
    glUniform1f(glGetUniformLocation(m_foamCompShader, "uFoamBias"), m_params->foamBias);
    glUniform1f(glGetUniformLocation(m_foamCompShader, "uFoamStrength"), m_params->foamStrength);
    glUniform1f(glGetUniformLocation(m_foamCompShader, "uFoamDecay"), m_params->foamDecay);

    glBindImageTexture(0, m_displacementTex, 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(1, m_foamTex[prevIdx], 0, GL_FALSE, 0, GL_READ_ONLY, GL_RGBA32F);
    glBindImageTexture(2, m_foamTex[currIdx], 0, GL_FALSE, 0, GL_WRITE_ONLY, GL_RGBA32F);

    glDispatchCompute(gridDim, gridDim, 1);
    glMemoryBarrier(GL_TEXTURE_FETCH_BARRIER_BIT);

    m_foamIdx = currIdx;

    // Generate mipmaps on normal map to prevent aliasing
    glBindTexture(GL_TEXTURE_2D, m_normalTex);
    glGenerateMipmap(GL_TEXTURE_2D);
}

void OceanSimulation::render(const glm::mat4& viewProj, const glm::vec3& cameraPos) const {
    glUseProgram(m_oceanShader);

    glUniform3fv(glGetUniformLocation(m_oceanShader, "uCameraPos"), 1, glm::value_ptr(cameraPos));
    glUniformMatrix4fv(glGetUniformLocation(m_oceanShader, "uViewProj"), 1, GL_FALSE, glm::value_ptr(viewProj));
    glUniform1f(glGetUniformLocation(m_oceanShader, "uTileScale"), m_params->tileScale);

    glm::vec3 sunDir = m_params->getSunDir();
    glUniform3fv(glGetUniformLocation(m_oceanShader, "uSunDir"), 1, glm::value_ptr(sunDir));
    glUniform3fv(glGetUniformLocation(m_oceanShader, "uSunColor"), 1, glm::value_ptr(m_params->sunColor));
    glUniform3fv(glGetUniformLocation(m_oceanShader, "uDeepColor"), 1, glm::value_ptr(m_params->deepColor));
    glUniform3fv(glGetUniformLocation(m_oceanShader, "uScatterColor"), 1, glm::value_ptr(m_params->scatterColor));
    glUniform1f(glGetUniformLocation(m_oceanShader, "uSpecPower"), m_params->specPower);
    glUniform1f(glGetUniformLocation(m_oceanShader, "uSpecStrength"), m_params->specStrength);

    // Bind textures matching ocean.vert / ocean.frag texture units
    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, m_displacementTex);
    glUniform1i(glGetUniformLocation(m_oceanShader, "uDisplacementMap"), 0);

    glActiveTexture(GL_TEXTURE1);
    glBindTexture(GL_TEXTURE_2D, m_normalTex);
    glUniform1i(glGetUniformLocation(m_oceanShader, "uNormalMap"), 1);

    glActiveTexture(GL_TEXTURE2);
    glBindTexture(GL_TEXTURE_2D, m_foamTex[m_foamIdx]);
    glUniform1i(glGetUniformLocation(m_oceanShader, "uFoamMap"), 2);

    glActiveTexture(GL_TEXTURE3);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_skyboxTex);
    glUniform1i(glGetUniformLocation(m_oceanShader, "uSkybox"), 3);

    glBindVertexArray(m_vao);
    glDrawElements(GL_TRIANGLES, m_indexCount, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void OceanSimulation::renderSkybox(const glm::mat4& view, const glm::mat4& proj) const {
    glDepthFunc(GL_LEQUAL);
    glUseProgram(m_skyboxShader);

    glm::mat4 viewProjNoTranslation = proj * glm::mat4(glm::mat3(view));
    glUniformMatrix4fv(glGetUniformLocation(m_skyboxShader, "uViewProjNoTranslation"), 1, GL_FALSE,
                       glm::value_ptr(viewProjNoTranslation));

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_CUBE_MAP, m_skyboxTex);
    glUniform1i(glGetUniformLocation(m_skyboxShader, "uSkybox"), 0);

    glBindVertexArray(m_skyboxVAO);
    glDrawArrays(GL_TRIANGLES, 0, 36);
    glBindVertexArray(0);

    glDepthFunc(GL_LESS);
}

std::string OceanSimulation::loadFile(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        std::cerr << "Failed to open shader file: " << path << "\n";
        return "";
    }

    std::stringstream ss;
    ss << file.rdbuf();

    return ss.str();
}

GLuint OceanSimulation::compileShader(GLenum type, const std::string& path) {
    std::string src = loadFile(path);
    if (src.empty()) {
        return 0;
    }

    GLuint shader = glCreateShader(type);
    const char* cStr = src.c_str();
    glShaderSource(shader, 1, &cStr, nullptr);
    glCompileShader(shader);

    GLint ok = 0;
    glGetShaderiv(shader, GL_COMPILE_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetShaderInfoLog(shader, sizeof(log), nullptr, log);
        std::cerr << "Shader compile error (" << path << "):\n" << log << "\n";

        glDeleteShader(shader);
        return 0;
    }

    return shader;
}

GLuint OceanSimulation::createComputeProgram(const std::string& compPath) {
    GLuint comp = compileShader(GL_COMPUTE_SHADER, compPath);
    if (!comp) {
        return 0;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, comp);
    glLinkProgram(prog);
    glDeleteShader(comp);

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "Compute link error (" << compPath << "):\n" << log << "\n";

        glDeleteProgram(prog);
        return 0;
    }

    return prog;
}

GLuint OceanSimulation::createGraphicsProgram(const std::string& vertPath, const std::string& fragPath) {
    GLuint vert = compileShader(GL_VERTEX_SHADER, vertPath);
    GLuint frag = compileShader(GL_FRAGMENT_SHADER, fragPath);
    if (!vert || !frag) {
        glDeleteShader(vert);
        glDeleteShader(frag);
        return 0;
    }

    GLuint prog = glCreateProgram();
    glAttachShader(prog, vert);
    glAttachShader(prog, frag);
    glLinkProgram(prog);
    glDeleteShader(vert);
    glDeleteShader(frag);

    GLint ok = 0;
    glGetProgramiv(prog, GL_LINK_STATUS, &ok);
    if (!ok) {
        char log[1024];
        glGetProgramInfoLog(prog, sizeof(log), nullptr, log);
        std::cerr << "Graphics link error (" << vertPath << ", " << fragPath << "):\n" << log << "\n";

        glDeleteProgram(prog);
        return 0;
    }

    return prog;
}

void OceanSimulation::createSkyboxMesh() {
    float skyboxVertices[] = {-1.0f, 1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f,
                              1.0f,  -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f,

                              -1.0f, -1.0f, 1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  -1.0f,
                              -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f, 1.0f,

                              1.0f,  -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,
                              1.0f,  1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f, -1.0f,

                              -1.0f, -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,  1.0f,  1.0f,
                              1.0f,  1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f, -1.0f, 1.0f,

                              -1.0f, 1.0f,  -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,  1.0f,
                              1.0f,  1.0f,  1.0f,  -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f,  -1.0f,

                              -1.0f, -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, -1.0f,
                              1.0f,  -1.0f, -1.0f, -1.0f, -1.0f, 1.0f,  1.0f,  -1.0f, 1.0f};

    glGenVertexArrays(1, &m_skyboxVAO);
    glGenBuffers(1, &m_skyboxVBO);
    glBindVertexArray(m_skyboxVAO);
    glBindBuffer(GL_ARRAY_BUFFER, m_skyboxVBO);
    glBufferData(GL_ARRAY_BUFFER, sizeof(skyboxVertices), skyboxVertices, GL_STATIC_DRAW);
    glEnableVertexAttribArray(0);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, 3 * sizeof(float), (void*)0);
    glBindVertexArray(0);
}

GLuint OceanSimulation::loadCubemap(const std::vector<std::string>& faces) {
    GLuint tex = 0;
    glGenTextures(1, &tex);
    glBindTexture(GL_TEXTURE_CUBE_MAP, tex);

    // stbi_set_flip_vertically_on_load(false);

    int width, height, channelCount;
    for (unsigned int i = 0; i < faces.size(); i++) {
        unsigned char* data = stbi_load(faces[i].c_str(), &width, &height, &channelCount, 0);
        if (data) {
            GLenum format = (channelCount == 4) ? GL_RGBA : GL_RGB;
            glTexImage2D(GL_TEXTURE_CUBE_MAP_POSITIVE_X + i, 0, format, width, height, 0, format, GL_UNSIGNED_BYTE,
                         data);
            stbi_image_free(data);
        } else {
            std::cerr << "Cubemap failed to load: " << faces[i] << "\n";
        }
    }

    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
    glTexParameteri(GL_TEXTURE_CUBE_MAP, GL_TEXTURE_WRAP_R, GL_CLAMP_TO_EDGE);

    return tex;
}
