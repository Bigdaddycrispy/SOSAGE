#include <cmath>
#include <glm/glm.hpp>
#include <memory>
#include <vector>

#include "core/Input.h"
#include "scene/Scene.h"

namespace sosage {

class Spinner : public Behaviour {
public:
    float degreesPerSecond = 45.0f;

    void OnUpdate(float dt) override {
        entity->transform.rotation.y += degreesPerSecond * dt;
    }

    void Properties(std::vector<Property>& out) override {
        out.push_back({"degreesPerSecond", &degreesPerSecond, -720.0f, 720.0f, 1.0f});
    }
};
SOSAGE_BEHAVIOUR(Spinner)

class Bobber : public Behaviour {
public:
    float amplitude = 0.4f;
    float speed = 2.0f;

    void OnStart() override {
        baseY_ = entity->transform.position.y;
    }

    void OnUpdate(float) override {
        entity->transform.position.y = baseY_ + std::sin(static_cast<float>(scene->time) * speed) * amplitude;
    }

    void OnStop() override {
        entity->transform.position.y = baseY_;
    }

    void Properties(std::vector<Property>& out) override {
        out.push_back({"amplitude", &amplitude, 0.0f, 5.0f, 0.05f});
        out.push_back({"speed", &speed, 0.0f, 20.0f, 0.1f});
    }

private:
    float baseY_ = 0.0f;
};
SOSAGE_BEHAVIOUR(Bobber)

class WasdMover : public Behaviour {
public:
    float speed = 4.0f;

    void OnUpdate(float dt) override {
        glm::vec3 dir(0.0f);
        if (Input::KeyDown(Key::W) || Input::KeyDown(Key::Up)) dir.z -= 1.0f;
        if (Input::KeyDown(Key::S) || Input::KeyDown(Key::Down)) dir.z += 1.0f;
        if (Input::KeyDown(Key::A) || Input::KeyDown(Key::Left)) dir.x -= 1.0f;
        if (Input::KeyDown(Key::D) || Input::KeyDown(Key::Right)) dir.x += 1.0f;
        if (glm::dot(dir, dir) > 0.0f) {
            entity->transform.position += glm::normalize(dir) * speed * dt;
        }
    }

    void Properties(std::vector<Property>& out) override {
        out.push_back({"speed", &speed, 0.0f, 50.0f, 0.1f});
    }
};
SOSAGE_BEHAVIOUR(WasdMover)

}
