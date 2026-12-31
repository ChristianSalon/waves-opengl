#include <iostream>
#include <memory>

#include <glad/glad.h>
#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>
#include <imgui_impl_glfw.h>
#include <imgui_impl_opengl3.h>

#define STB_IMAGE_IMPLEMENTATION
#include <stb_image.h>

#include "camera.h"
#include "ocean_params.h"
#include "simulation.h"

static void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (auto* cam = static_cast<Camera*>(glfwGetWindowUserPointer(window))) {
        cam->onKey(key, action);
    }
}

static void mouse_button_callback(GLFWwindow* window, int button, int action, int mods) {
    if (auto* cam = static_cast<Camera*>(glfwGetWindowUserPointer(window))) {
        cam->onMouseButton(button, action);
    }
}

static void cursor_pos_callback(GLFWwindow* window, double x, double y) {
    if (auto* cam = static_cast<Camera*>(glfwGetWindowUserPointer(window))) {
        cam->onCursorPos(x, y);
    }
}

static void scroll_callback(GLFWwindow* window, double xOffset, double yOffset) {
    if (auto* cam = static_cast<Camera*>(glfwGetWindowUserPointer(window))) {
        cam->onScroll(yOffset);
    }
}

static void framebuffer_size_callback(GLFWwindow* window, int width, int height) { glViewport(0, 0, width, height); }

static void drawOceanUI(std::shared_ptr<OceanParams> params, bool& rebuildSpectrum) {
    ImGui::Begin("Tessendorf Waves");

    ImGui::Text("FPS: %.1f (%.2f ms)", ImGui::GetIO().Framerate, 1000.0f / ImGui::GetIO().Framerate);
    ImGui::Separator();

    // Spectrum
    if (ImGui::CollapsingHeader("Spectrum", ImGuiTreeNodeFlags_DefaultOpen)) {
        if (ImGui::SliderFloat("Patch Size (L)", &params->L, 20.0f, 2000.0f, "%.1f m")) {
            rebuildSpectrum = true;
        }
        if (ImGui::SliderFloat("Wind Angle", &params->windAngleDeg, 0.0f, 360.0f, "%.0f deg")) {
            rebuildSpectrum = true;
        }
        if (ImGui::SliderFloat("Wind Speed", &params->windSpeed, 1.0f, 60.0f, "%.1f m/s")) {
            rebuildSpectrum = true;
        }
        if (ImGui::SliderFloat("Amplitude (A)", &params->amplitude, 0.00001f, 0.01f, "%.5f",
                               ImGuiSliderFlags_Logarithmic)) {
            rebuildSpectrum = true;
        }
        if (ImGui::SliderFloat("Small Wave Cutoff", &params->smallWaveCutoff, 0.01f, 2.0f, "%.3f m")) {
            rebuildSpectrum = true;
        }

        if (ImGui::Button("Randomize Seed")) {
            params->seed += 1u;
            rebuildSpectrum = true;
        }
        ImGui::SameLine();
        ImGui::Text("Seed: %u", params->seed);
    }

    // Waves and Assembly
    if (ImGui::CollapsingHeader("Waves", ImGuiTreeNodeFlags_DefaultOpen)) {
        ImGui::Checkbox("Pause Simulation", &params->pauseTime);
        ImGui::SliderFloat("Time Scale", &params->timeScale, 0.0f, 4.0f, "%.2fx");
        ImGui::SliderFloat("Choppiness (lambda)", &params->choppiness, 0.0f, 3.0f, "%.2f");
        ImGui::SliderFloat("Height Scale", &params->heightScale, 0.01f, 3.0f, "%.2f");
        ImGui::SliderFloat("Tile Scale", &params->tileScale, 1.0f, 32.0f, "%.1f");
    }

    // Foam
    if (ImGui::CollapsingHeader("Foam")) {
        ImGui::SliderFloat("Foam Bias (J)", &params->foamBias, 0.0f, 1.5f, "%.2f");
        ImGui::SliderFloat("Foam Strength", &params->foamStrength, 0.0f, 5.0f, "%.2f");
        ImGui::SliderFloat("Foam Decay", &params->foamDecay, 0.05f, 3.0f, "%.2f /s");
    }

    // Shading
    if (ImGui::CollapsingHeader("Shading and Lighting")) {
        ImGui::SliderFloat("Sun Elevation", &params->sunElevationDeg, 1.0f, 89.0f, "%.1f deg");
        ImGui::SliderFloat("Sun Azimuth", &params->sunAzimuthDeg, 0.0f, 360.0f, "%.1f deg");
        ImGui::ColorEdit3("Sun Color", &params->sunColor.x);
        ImGui::ColorEdit3("Deep Color", &params->deepColor.x);
        ImGui::ColorEdit3("Scatter Color", &params->scatterColor.x);
        ImGui::SliderFloat("Specular Power", &params->specPower, 16.0f, 1024.0f, "%.0f");
        ImGui::SliderFloat("Specular Strength", &params->specStrength, 0.0f, 5.0f, "%.2f");
    }

    if (ImGui::Button("Reset Defaults")) {
        *params = OceanParams{};
        rebuildSpectrum = true;
    }

    ImGui::End();
}

int main() {
    // Initialize GLFW
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW\n";
        return -1;
    }
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 4);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 5);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(1280, 720, "Tessendorf Waves", nullptr, nullptr);
    if (!window) {
        std::cerr << "Failed to create GLFW window\n";
        glfwTerminate();
        return -1;
    }
    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    // Initialize GLAD
    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress)) {
        std::cerr << "Failed to initialize GLAD\n";
        return -1;
    }

    glPolygonMode(GL_FRONT_AND_BACK, GL_FILL);
    glEnable(GL_DEPTH_TEST);

    Camera camera;
    glfwSetWindowUserPointer(window, &camera);
    glfwSetKeyCallback(window, key_callback);
    glfwSetMouseButtonCallback(window, mouse_button_callback);
    glfwSetCursorPosCallback(window, cursor_pos_callback);
    glfwSetScrollCallback(window, scroll_callback);

    // Initialize ImGui
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 450 core");

    // Simulation state
    bool rebuildSpectrum = true;
    float simTime = 0.0f;
    float lastFrame = static_cast<float>(glfwGetTime());

    // Ocean simulation and renderer
    std::shared_ptr<OceanParams> params = std::make_shared<OceanParams>();
    OceanSimulation sim{params};
    sim.initialize();

    // Main Loop
    while (!glfwWindowShouldClose(window)) {
        // Process simulation time
        float currentFrame = static_cast<float>(glfwGetTime());
        float deltaTime = currentFrame - lastFrame;
        lastFrame = currentFrame;

        // Advance simulation if not paused
        if (!params->pauseTime) {
            simTime += deltaTime * params->timeScale;
        }

        glfwPollEvents();

        camera.update(deltaTime);

        // Initialize new frame
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        drawOceanUI(params, rebuildSpectrum);

        // Reinitialize ocean spectrum if needed
        if (rebuildSpectrum) {
            sim.generateInitialSpectrum();
            rebuildSpectrum = false;
        }

        // Update wave simulation
        sim.update(simTime, deltaTime);

        glClearColor(0.0f, 0.0f, 0.0f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        int width, height;
        glfwGetFramebufferSize(window, &width, &height);
        float aspect = (height > 0) ? static_cast<float>(width) / static_cast<float>(height) : 16.0f / 9.0f;

        glm::mat4 view = camera.getView();
        glm::mat4 proj = glm::perspective(glm::radians(45.0f), aspect, 0.1f, 10000.0f);
        glm::mat4 viewProj = proj * view;

        // Render ocean
        sim.render(viewProj, camera.pos);
        sim.renderSkybox(view, proj);

        // Render ImGui
        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
    }

    // Cleanup
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();

    glfwDestroyWindow(window);
    glfwTerminate();

    return 0;
}
