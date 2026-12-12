#pragma once

#include <glad/gl.h>

namespace sosage {

class Framebuffer {
public:
    void Resize(int width, int height);
    void Bind() const;
    void Unbind() const;
    void Destroy();
    GLuint ColorTexture() const { return color_; }
    int Width() const { return width_; }
    int Height() const { return height_; }

private:
    GLuint fbo_ = 0;
    GLuint color_ = 0;
    GLuint depth_ = 0;
    int width_ = 0;
    int height_ = 0;
};

}
