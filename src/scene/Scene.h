#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <memory>
#include <optional>
#include <string>
#include <vector>

#include "render/Primitives.h"
#include "script/Behaviour.h"

namespace sosage {

struct Transform {
    glm::vec3 position{0.0f};
    glm::vec3 rotation{0.0f};
    glm::vec3 scale{1.0f};

    glm::mat4 Matrix() const;
    glm::vec3 Forward() const;
};

struct MeshRenderer {
    Primitive primitive = Primitive::Cube;
    glm::vec3 color{0.8f};
    float metallic = 0.0f;
    float roughness = 0.5f;
};

enum class LightType { Directional, Point };

struct Light {
    LightType type = LightType::Point;
    glm::vec3 color{1.0f};
    float intensity = 20.0f;
    float range = 12.0f;
};

struct Camera {
    float fovDegrees = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 500.0f;
};

struct ScriptSlot {
    std::string name;
    std::unique_ptr<Behaviour> instance;
    bool started = false;
};

struct Entity {
    uint32_t id = 0;
    std::string name = "Entity";
    bool active = true;
    bool pendingDestroy = false;
    Transform transform;
    std::optional<MeshRenderer> mesh;
    std::optional<Light> light;
    std::optional<Camera> camera;
    std::vector<ScriptSlot> scripts;
};

class Scene {
public:
    Entity& Create(const std::string& name);
    Entity& CreatePrimitive(Primitive primitive, const std::string& name);
    Entity& Duplicate(uint32_t id);
    Entity* Find(uint32_t id);
    const Entity* Find(uint32_t id) const;
    Entity* FindCamera();
    void Destroy(uint32_t id);
    void ProcessDestroys();

    bool AddScript(Entity& entity, const std::string& scriptName);
    void StartScripts();
    void UpdateScripts(float dt);
    void StopScripts();

    std::unique_ptr<Scene> Clone() const;

    std::vector<std::unique_ptr<Entity>>& Entities() { return entities_; }
    const std::vector<std::unique_ptr<Entity>>& Entities() const { return entities_; }
    bool Running() const { return running_; }
    double time = 0.0;

private:
    void CopyEntity(const Entity& from, Entity& to);

    std::vector<std::unique_ptr<Entity>> entities_;
    uint32_t nextId_ = 1;
    bool running_ = false;
};

}
