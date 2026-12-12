#pragma once

#include <glm/glm.hpp>

namespace sosage {

namespace Key {
enum : int {
    Space = 32,
    A = 65,
    D = 68,
    E = 69,
    Q = 81,
    S = 83,
    W = 87,
    Escape = 256,
    Right = 262,
    Left = 263,
    Down = 264,
    Up = 265,
    LeftShift = 340,
    LeftControl = 341
};
}

struct InputState {
    bool keys[512] = {};
    bool mouseButtons[8] = {};
    glm::vec2 mouseDelta{0.0f};
};

inline InputState& GetInputState() {
    static InputState state;
    return state;
}

struct Input {
    static bool KeyDown(int key) {
        return key >= 0 && key < 512 && GetInputState().keys[key];
    }
    static bool MouseDown(int button) {
        return button >= 0 && button < 8 && GetInputState().mouseButtons[button];
    }
    static glm::vec2 MouseDelta() {
        return GetInputState().mouseDelta;
    }
};

}
