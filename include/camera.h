#define GLFW_INCLUDE_NONE
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>
#include <imgui.h>

class Camera {
  public:
    glm::vec3 pos = {0.0f, 50.0f, 0.0f};
    float yaw = -90.0f;
    float pitch = -15.0f;
    float speed = 100.0f;
    float sens = 0.12f;

    glm::vec3 getFront() const {
        float y = glm::radians(yaw);
        float p = glm::radians(pitch);
        return glm::normalize(glm::vec3(std::cos(y) * std::cos(p), std::sin(p), std::sin(y) * std::cos(p)));
    }

    glm::mat4 getView() const { return glm::lookAt(pos, pos + getFront(), glm::vec3(0.0f, 1.0f, 0.0f)); }

    void onKey(int key, int action) {
        if (key >= 0 && key < 512) {
            if (action == GLFW_PRESS) {
                m_keys[key] = true;
            }
            if (action == GLFW_RELEASE) {
                m_keys[key] = false;
            }
        }
    }

    void onMouseButton(int button, int action) {
        if (button == GLFW_MOUSE_BUTTON_LEFT) {
            if (action == GLFW_PRESS && !ImGui::GetIO().WantCaptureMouse) {
                m_looking = true;
                m_firstMouse = true;
            } else if (action == GLFW_RELEASE) {
                m_looking = false;
            }
        }
    }

    void onCursorPos(double x, double y) {
        if (!m_looking) {
            return;
        }

        if (m_firstMouse) {
            m_lastX = x;
            m_lastY = y;
            m_firstMouse = false;
        }

        yaw += static_cast<float>(x - m_lastX) * sens;
        pitch -= static_cast<float>(y - m_lastY) * sens;
        pitch = glm::clamp(pitch, -89.0f, 89.0f);

        m_lastX = x;
        m_lastY = y;
    }

    void onScroll(double yOffset) {}

    void update(float dt) {
        if (ImGui::GetIO().WantCaptureKeyboard) {
            return;
        }

        glm::vec3 front = getFront();
        glm::vec3 right = glm::normalize(glm::cross(front, glm::vec3(0.0f, 1.0f, 0.0f)));
        glm::vec3 up(0.0f, 1.0f, 0.0f);

        float vel = speed * dt;
        if (m_keys[GLFW_KEY_LEFT_SHIFT]) {
            vel *= 2.5f;
        }

        if (m_keys[GLFW_KEY_W]) {
            pos += front * vel;
        }
        if (m_keys[GLFW_KEY_S]) {
            pos -= front * vel;
        }
        if (m_keys[GLFW_KEY_A]) {
            pos -= right * vel;
        }
        if (m_keys[GLFW_KEY_D]) {
            pos += right * vel;
        }
        if (m_keys[GLFW_KEY_E]) {
            pos += up * vel;
        }
        if (m_keys[GLFW_KEY_Q]) {
            pos -= up * vel;
        }
    }

  private:
    bool m_keys[512]{};
    bool m_looking{false};
    bool m_firstMouse{true};
    double m_lastX{0.0};
    double m_lastY{0.0};
};
