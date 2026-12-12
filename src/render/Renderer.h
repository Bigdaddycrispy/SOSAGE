#pragma once

#include <glad/gl.h>

#include <cstdint>
#include <glm/glm.hpp>

#include "render/Framebuffer.h"
#include "render/Mesh.h"
#include "scene/Scene.h"

namespace sosage {

struct RenderView {
    glm::mat4 view{1.0f};
    glm::mat4 proj{1.0f};
    glm::vec3 position{0.0f};
};

class Renderer {
public:
    bool Init();
    void Shutdown();
    void Render(Scene& scene, const RenderView& view, Framebuffer& target, uint32_t selectedId, bool drawGrid);

private:
    void DrawGrid(const RenderView& view);
    void DrawSelection(const Entity& entity, const RenderView& view);

    GLuint lit_ = 0;
    GLuint line_ = 0;
    Mesh meshes_[static_cast<int>(Primitive::Count)];
    GLuint gridVao_ = 0;
    GLuint gridVbo_ = 0;
    GLsizei minorCount_ = 0;
    GLsizei majorCount_ = 0;
};

}
