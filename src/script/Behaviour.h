#pragma once

#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace sosage {

struct Entity;
class Scene;

struct Property {
    const char* name;
    float* value;
    float minValue = 0.0f;
    float maxValue = 0.0f;
    float speed = 0.1f;
};

class Behaviour {
public:
    virtual ~Behaviour() = default;
    virtual void OnStart() {}
    virtual void OnUpdate(float dt) { (void)dt; }
    virtual void OnStop() {}
    virtual void Properties(std::vector<Property>& out) { (void)out; }

    Entity* entity = nullptr;
    Scene* scene = nullptr;
};

using BehaviourFactory = std::function<std::unique_ptr<Behaviour>()>;

class ScriptRegistry {
public:
    static ScriptRegistry& Get();
    void Register(const std::string& name, BehaviourFactory factory);
    std::unique_ptr<Behaviour> Create(const std::string& name) const;
    std::vector<std::string> Names() const;

private:
    struct Item {
        std::string name;
        BehaviourFactory factory;
    };
    std::vector<Item> items_;
};

struct BehaviourRegistrar {
    BehaviourRegistrar(const char* name, BehaviourFactory factory);
};

struct ScriptLanguage {
    const char* name;
    const char* extension;
    bool available;
};

const std::vector<ScriptLanguage>& ScriptLanguages();

}

#define SOSAGE_BEHAVIOUR(Class) \
    static ::sosage::BehaviourRegistrar sosageRegistrar_##Class(#Class, [] { return std::make_unique<Class>(); });
