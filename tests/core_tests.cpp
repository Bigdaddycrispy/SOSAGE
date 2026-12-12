#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <glm/glm.hpp>

#include "render/Primitives.h"
#include "scene/Scene.h"

using namespace sosage;

static int failures = 0;

#define CHECK(cond)                                                          \
    do {                                                                     \
        if (!(cond)) {                                                       \
            std::printf("FAIL line %d: %s\n", __LINE__, #cond);              \
            ++failures;                                                      \
        }                                                                    \
    } while (0)

class Counter : public Behaviour {
public:
    float step = 1.0f;
    int starts = 0;
    int updates = 0;
    int stops = 0;
    void OnStart() override { ++starts; }
    void OnUpdate(float) override {
        ++updates;
        entity->transform.position.x += step;
    }
    void OnStop() override { ++stops; }
    void Properties(std::vector<Property>& out) override { out.push_back({"step", &step}); }
};
SOSAGE_BEHAVIOUR(Counter)

static void TestPrimitives() {
    for (int i = 0; i < static_cast<int>(Primitive::Count); ++i) {
        MeshData data = BuildPrimitive(static_cast<Primitive>(i));
        CHECK(!data.vertices.empty());
        CHECK(!data.indices.empty());
        CHECK(data.indices.size() % 3 == 0);
        for (uint32_t index : data.indices) {
            CHECK(index < data.VertexCount());
        }
        float maxExtent = 0.0f;
        for (size_t v = 0; v < data.VertexCount(); ++v) {
            for (int c = 0; c < 3; ++c) {
                maxExtent = std::max(maxExtent, std::fabs(data.vertices[v * 8 + c]));
            }
        }
        CHECK(maxExtent <= 0.5001f);
        int outward = 0;
        int total = 0;
        for (size_t t = 0; t + 2 < data.indices.size(); t += 3) {
            auto pos = [&](uint32_t idx) {
                const float* p = &data.vertices[idx * 8];
                return glm::vec3(p[0], p[1], p[2]);
            };
            auto nrm = [&](uint32_t idx) {
                const float* p = &data.vertices[idx * 8];
                return glm::vec3(p[3], p[4], p[5]);
            };
            glm::vec3 g = glm::cross(pos(data.indices[t + 1]) - pos(data.indices[t]), pos(data.indices[t + 2]) - pos(data.indices[t]));
            if (glm::dot(g, g) < 1e-12f) continue;
            ++total;
            if (glm::dot(g, nrm(data.indices[t]) + nrm(data.indices[t + 1]) + nrm(data.indices[t + 2])) > 0.0f) ++outward;
        }
        CHECK(total > 0 && outward == total);
    }
}

static void TestSceneLifecycle() {
    Scene scene;
    Entity& a = scene.CreatePrimitive(Primitive::Cube, "A");
    uint32_t id = a.id;
    CHECK(scene.AddScript(a, "Counter"));
    CHECK(!scene.AddScript(a, "DoesNotExist"));
    auto* counter = static_cast<Counter*>(a.scripts[0].instance.get());
    counter->step = 2.5f;

    auto clone = scene.Clone();
    Entity* cloned = clone->Find(id);
    CHECK(cloned != nullptr);
    CHECK(cloned != &a);
    CHECK(cloned->mesh.has_value());
    CHECK(cloned->scripts.size() == 1);
    CHECK(static_cast<Counter*>(cloned->scripts[0].instance.get())->step == 2.5f);
    CHECK(cloned->scripts[0].instance->entity == cloned);
    CHECK(cloned->scripts[0].instance->scene == clone.get());

    scene.StartScripts();
    scene.UpdateScripts(0.016f);
    scene.UpdateScripts(0.016f);
    CHECK(counter->starts == 1);
    CHECK(counter->updates == 2);
    CHECK(std::fabs(a.transform.position.x - 5.0f) < 1e-5f);
    CHECK(static_cast<Counter*>(cloned->scripts[0].instance.get())->updates == 0);
    scene.StopScripts();
    CHECK(counter->stops == 1);
    CHECK(!scene.Running());

    scene = Scene();
}

static void TestDestroyAndDuplicate() {
    Scene scene;
    Entity& a = scene.Create("A");
    Entity& b = scene.Create("B");
    uint32_t aId = a.id;
    uint32_t bId = b.id;
    CHECK(aId != bId);
    Entity& copy = scene.Duplicate(aId);
    CHECK(copy.id != aId && copy.id != bId);
    scene.Destroy(bId);
    CHECK(scene.Find(bId) == nullptr);
    scene.ProcessDestroys();
    CHECK(scene.Entities().size() == 2);
    CHECK(scene.Find(aId) != nullptr);
}

static void TestCamera() {
    Scene scene;
    CHECK(scene.FindCamera() == nullptr);
    Entity& cam = scene.Create("Cam");
    cam.camera = Camera{};
    CHECK(scene.FindCamera() == &cam);
    cam.active = false;
    CHECK(scene.FindCamera() == nullptr);
}

int main() {
    TestPrimitives();
    TestSceneLifecycle();
    TestDestroyAndDuplicate();
    TestCamera();
    if (failures == 0) {
        std::printf("all core tests passed\n");
        return 0;
    }
    std::printf("%d failures\n", failures);
    return 1;
}
