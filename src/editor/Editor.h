#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>

#include "render/Framebuffer.h"
#include "render/Renderer.h"
#include "scene/Scene.h"

struct GLFWwindow;

namespace sosage {

struct EditorCamera {
    glm::vec3 position{0.0f, 3.0f, 9.0f};
    float yaw = -90.0f;
    float pitch = -15.0f;
    float speed = 6.0f;
    float fov = 60.0f;

    glm::vec3 Forward() const;
};

class Editor {
public:
    bool Init();
    void Run();
    void Shutdown();

private:
    void UpdateGame(float dt);
    void DrawUI();
    void DrawMenuBar();
    void DrawDockHost();
    void DrawHierarchy();
    void DrawInspector();
    void DrawViewport();
    void DrawConsole();
    void AddEntityMenu();
    void BuildDefaultLayout(unsigned int dockId, float width, float height);
    void BuildDefaultScene();
    void UpdateFlyCamera(float dt);
    void Pick(const glm::mat4& view, const glm::mat4& proj, const glm::vec2& mouse, const glm::vec2& size);
    void Play();
    void Stop();

    GLFWwindow* window_ = nullptr;
    Renderer renderer_;
    Framebuffer framebuffer_;
    std::unique_ptr<Scene> scene_;
    std::unique_ptr<Scene> snapshot_;
    EditorCamera camera_;
    uint32_t selected_ = 0;
    bool playing_ = false;
    bool viewportHovered_ = false;
    bool viewportFocused_ = false;
    bool flying_ = false;
    float frameDt_ = 0.016f;
    glm::dvec2 lastCursor_{0.0};
};

}
