#include "scene/Scene.h"

#include <algorithm>
#include <cstring>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtc/quaternion.hpp>

#include "core/Log.h"

namespace sosage {

glm::mat4 Transform::Matrix() const {
    glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
    m *= glm::mat4_cast(glm::quat(glm::radians(rotation)));
    return glm::scale(m, scale);
}

glm::vec3 Transform::Forward() const {
    return glm::quat(glm::radians(rotation)) * glm::vec3(0.0f, 0.0f, -1.0f);
}

Entity& Scene::Create(const std::string& name) {
    auto entity = std::make_unique<Entity>();
    entity->id = nextId_++;
    entity->name = name;
    entities_.push_back(std::move(entity));
    return *entities_.back();
}

Entity& Scene::CreatePrimitive(Primitive primitive, const std::string& name) {
    Entity& entity = Create(name);
    MeshRenderer mesh;
    mesh.primitive = primitive;
    entity.mesh = mesh;
    return entity;
}

Entity* Scene::Find(uint32_t id) {
    for (auto& entity : entities_) {
        if (entity->id == id && !entity->pendingDestroy) {
            return entity.get();
        }
    }
    return nullptr;
}

const Entity* Scene::Find(uint32_t id) const {
    for (const auto& entity : entities_) {
        if (entity->id == id && !entity->pendingDestroy) {
            return entity.get();
        }
    }
    return nullptr;
}

Entity* Scene::FindCamera() {
    for (auto& entity : entities_) {
        if (entity->active && !entity->pendingDestroy && entity->camera) {
            return entity.get();
        }
    }
    return nullptr;
}

void Scene::Destroy(uint32_t id) {
    for (auto& entity : entities_) {
        if (entity->id == id) {
            entity->pendingDestroy = true;
        }
    }
}

void Scene::ProcessDestroys() {
    for (auto& entity : entities_) {
        if (entity->pendingDestroy && running_) {
            for (auto& slot : entity->scripts) {
                if (slot.started) {
                    slot.instance->OnStop();
                }
            }
        }
    }
    entities_.erase(std::remove_if(entities_.begin(), entities_.end(),
                                   [](const std::unique_ptr<Entity>& e) { return e->pendingDestroy; }),
                    entities_.end());
}

bool Scene::AddScript(Entity& entity, const std::string& scriptName) {
    auto instance = ScriptRegistry::Get().Create(scriptName);
    if (!instance) {
        Log::Error("Unknown script: " + scriptName);
        return false;
    }
    instance->entity = &entity;
    instance->scene = this;
    ScriptSlot slot;
    slot.name = scriptName;
    slot.instance = std::move(instance);
    entity.scripts.push_back(std::move(slot));
    return true;
}

void Scene::StartScripts() {
    running_ = true;
    time = 0.0;
    for (size_t i = 0; i < entities_.size(); ++i) {
        Entity* entity = entities_[i].get();
        if (!entity->active) {
            continue;
        }
        for (size_t j = 0; j < entity->scripts.size(); ++j) {
            ScriptSlot& slot = entity->scripts[j];
            if (!slot.started) {
                slot.started = true;
                slot.instance->OnStart();
            }
        }
    }
}

void Scene::UpdateScripts(float dt) {
    if (!running_) {
        return;
    }
    time += dt;
    for (size_t i = 0; i < entities_.size(); ++i) {
        Entity* entity = entities_[i].get();
        if (!entity->active || entity->pendingDestroy) {
            continue;
        }
        for (size_t j = 0; j < entity->scripts.size(); ++j) {
            ScriptSlot& slot = entity->scripts[j];
            if (!slot.started) {
                slot.started = true;
                slot.instance->OnStart();
            }
            slot.instance->OnUpdate(dt);
        }
    }
}

void Scene::StopScripts() {
    for (auto& entity : entities_) {
        for (auto& slot : entity->scripts) {
            if (slot.started) {
                slot.instance->OnStop();
                slot.started = false;
            }
        }
    }
    running_ = false;
}

static void CopyProperties(Behaviour& from, Behaviour& to) {
    std::vector<Property> source;
    std::vector<Property> target;
    from.Properties(source);
    to.Properties(target);
    for (const Property& a : source) {
        for (const Property& b : target) {
            if (std::strcmp(a.name, b.name) == 0) {
                *b.value = *a.value;
            }
        }
    }
}

void Scene::CopyEntity(const Entity& from, Entity& to) {
    to.name = from.name;
    to.active = from.active;
    to.transform = from.transform;
    to.mesh = from.mesh;
    to.light = from.light;
    to.camera = from.camera;
    for (const ScriptSlot& slot : from.scripts) {
        if (AddScript(to, slot.name)) {
            CopyProperties(*slot.instance, *to.scripts.back().instance);
        }
    }
}

Entity& Scene::Duplicate(uint32_t id) {
    const Entity* source = Find(id);
    Entity& copy = Create(source ? source->name + " Copy" : "Entity");
    if (source) {
        std::string name = copy.name;
        CopyEntity(*source, copy);
        copy.name = name;
    }
    return copy;
}

std::unique_ptr<Scene> Scene::Clone() const {
    auto scene = std::make_unique<Scene>();
    scene->nextId_ = nextId_;
    for (const auto& entity : entities_) {
        if (entity->pendingDestroy) {
            continue;
        }
        auto copy = std::make_unique<Entity>();
        copy->id = entity->id;
        Entity* raw = copy.get();
        scene->entities_.push_back(std::move(copy));
        scene->CopyEntity(*entity, *raw);
    }
    return scene;
}

}
