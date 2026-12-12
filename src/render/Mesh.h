#pragma once

#include <glad/gl.h>

#include "render/Primitives.h"

namespace sosage {

class Mesh {
public:
    void Upload(const MeshData& data);
    void Draw() const;
    void Destroy();

private:
    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei count_ = 0;
};

}
