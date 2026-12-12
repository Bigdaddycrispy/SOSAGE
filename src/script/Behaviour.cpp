#include "script/Behaviour.h"

namespace sosage {

ScriptRegistry& ScriptRegistry::Get() {
    static ScriptRegistry registry;
    return registry;
}

void ScriptRegistry::Register(const std::string& name, BehaviourFactory factory) {
    for (auto& item : items_) {
        if (item.name == name) {
            item.factory = std::move(factory);
            return;
        }
    }
    items_.push_back({name, std::move(factory)});
}

std::unique_ptr<Behaviour> ScriptRegistry::Create(const std::string& name) const {
    for (const auto& item : items_) {
        if (item.name == name) {
            return item.factory();
        }
    }
    return nullptr;
}

std::vector<std::string> ScriptRegistry::Names() const {
    std::vector<std::string> names;
    names.reserve(items_.size());
    for (const auto& item : items_) {
        names.push_back(item.name);
    }
    return names;
}

BehaviourRegistrar::BehaviourRegistrar(const char* name, BehaviourFactory factory) {
    ScriptRegistry::Get().Register(name, std::move(factory));
}

const std::vector<ScriptLanguage>& ScriptLanguages() {
    static const std::vector<ScriptLanguage> languages = {
        {"C++", "cpp", true},
        {"Soscript", "sos", false},
        {"Soscript Link", "soslink", false},
    };
    return languages;
}

}
