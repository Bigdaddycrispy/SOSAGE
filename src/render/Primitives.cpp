#include "render/Primitives.h"

#include <cmath>
#include <glm/glm.hpp>
#include <utility>

namespace sosage {

const char* PrimitiveName(Primitive primitive) {
    switch (primitive) {
        case Primitive::Cube: return "Cube";
        case Primitive::Sphere: return "Sphere";
        case Primitive::Plane: return "Plane";
        case Primitive::Cylinder: return "Cylinder";
        case Primitive::Cone: return "Cone";
        default: return "Unknown";
    }
}

namespace {

constexpr float Pi = 3.14159265358979f;

struct Builder {
    MeshData data;

    uint32_t Vertex(const glm::vec3& p, const glm::vec3& n, const glm::vec2& uv) {
        data.vertices.insert(data.vertices.end(), {p.x, p.y, p.z, n.x, n.y, n.z, uv.x, uv.y});
        return static_cast<uint32_t>(data.VertexCount() - 1);
    }

    void Triangle(uint32_t a, uint32_t b, uint32_t c) {
        data.indices.push_back(a);
        data.indices.push_back(b);
        data.indices.push_back(c);
    }

    void Quad(const glm::vec3& center, const glm::vec3& u, const glm::vec3& v, const glm::vec3& n) {
        uint32_t a = Vertex(center - u * 0.5f - v * 0.5f, n, {0, 0});
        uint32_t b = Vertex(center + u * 0.5f - v * 0.5f, n, {1, 0});
        uint32_t c = Vertex(center + u * 0.5f + v * 0.5f, n, {1, 1});
        uint32_t d = Vertex(center - u * 0.5f + v * 0.5f, n, {0, 1});
        Triangle(a, b, c);
        Triangle(a, c, d);
    }

    glm::vec3 Position(uint32_t index) const {
        const float* v = &data.vertices[static_cast<size_t>(index) * MeshData::FloatsPerVertex];
        return {v[0], v[1], v[2]};
    }

    glm::vec3 Normal(uint32_t index) const {
        const float* v = &data.vertices[static_cast<size_t>(index) * MeshData::FloatsPerVertex];
        return {v[3], v[4], v[5]};
    }

    void FixWinding() {
        for (size_t i = 0; i + 2 < data.indices.size(); i += 3) {
            uint32_t a = data.indices[i];
            uint32_t b = data.indices[i + 1];
            uint32_t c = data.indices[i + 2];
            glm::vec3 geometric = glm::cross(Position(b) - Position(a), Position(c) - Position(a));
            glm::vec3 expected = Normal(a) + Normal(b) + Normal(c);
            if (glm::dot(geometric, expected) < 0.0f) {
                std::swap(data.indices[i + 1], data.indices[i + 2]);
            }
        }
    }
};

MeshData BuildCube() {
    Builder b;
    const glm::vec3 x(1, 0, 0), y(0, 1, 0), z(0, 0, 1);
    b.Quad(x * 0.5f, y, z, x);
    b.Quad(-x * 0.5f, z, y, -x);
    b.Quad(y * 0.5f, z, x, y);
    b.Quad(-y * 0.5f, x, z, -y);
    b.Quad(z * 0.5f, x, y, z);
    b.Quad(-z * 0.5f, y, x, -z);
    b.FixWinding();
    return std::move(b.data);
}

MeshData BuildPlane() {
    Builder b;
    b.Quad({0, 0, 0}, {0, 0, 1}, {1, 0, 0}, {0, 1, 0});
    b.FixWinding();
    return std::move(b.data);
}

MeshData BuildSphere() {
    Builder b;
    const int stacks = 20;
    const int slices = 40;
    for (int i = 0; i <= stacks; ++i) {
        float theta = Pi * static_cast<float>(i) / stacks;
        for (int j = 0; j <= slices; ++j) {
            float phi = 2.0f * Pi * static_cast<float>(j) / slices;
            glm::vec3 n(std::sin(theta) * std::cos(phi), std::cos(theta), std::sin(theta) * std::sin(phi));
            b.Vertex(n * 0.5f, n, {static_cast<float>(j) / slices, static_cast<float>(i) / stacks});
        }
    }
    for (int i = 0; i < stacks; ++i) {
        for (int j = 0; j < slices; ++j) {
            uint32_t a = static_cast<uint32_t>(i * (slices + 1) + j);
            uint32_t c = a + static_cast<uint32_t>(slices + 1);
            b.Triangle(a, c, a + 1);
            b.Triangle(a + 1, c, c + 1);
        }
    }
    b.FixWinding();
    return std::move(b.data);
}

MeshData BuildCylinder() {
    Builder b;
    const int segments = 40;
    for (int k = 0; k <= segments; ++k) {
        float t = static_cast<float>(k) / segments;
        float angle = 2.0f * Pi * t;
        glm::vec3 n(std::cos(angle), 0.0f, std::sin(angle));
        b.Vertex(n * 0.5f + glm::vec3(0, -0.5f, 0), n, {t, 0});
        b.Vertex(n * 0.5f + glm::vec3(0, 0.5f, 0), n, {t, 1});
    }
    for (int k = 0; k < segments; ++k) {
        uint32_t i = static_cast<uint32_t>(k * 2);
        b.Triangle(i, i + 1, i + 2);
        b.Triangle(i + 2, i + 1, i + 3);
    }
    for (int cap = 0; cap < 2; ++cap) {
        float y = cap == 0 ? -0.5f : 0.5f;
        glm::vec3 n(0, cap == 0 ? -1.0f : 1.0f, 0);
        uint32_t center = b.Vertex({0, y, 0}, n, {0.5f, 0.5f});
        uint32_t first = static_cast<uint32_t>(b.data.VertexCount());
        for (int k = 0; k <= segments; ++k) {
            float angle = 2.0f * Pi * static_cast<float>(k) / segments;
            glm::vec3 p(std::cos(angle) * 0.5f, y, std::sin(angle) * 0.5f);
            b.Vertex(p, n, {p.x + 0.5f, p.z + 0.5f});
        }
        for (int k = 0; k < segments; ++k) {
            b.Triangle(center, first + static_cast<uint32_t>(k), first + static_cast<uint32_t>(k) + 1);
        }
    }
    b.FixWinding();
    return std::move(b.data);
}

MeshData BuildCone() {
    Builder b;
    const int segments = 40;
    for (int k = 0; k <= segments; ++k) {
        float t = static_cast<float>(k) / segments;
        float angle = 2.0f * Pi * t;
        glm::vec3 n = glm::normalize(glm::vec3(std::cos(angle), 0.5f, std::sin(angle)));
        b.Vertex(glm::vec3(std::cos(angle) * 0.5f, -0.5f, std::sin(angle) * 0.5f), n, {t, 0});
        b.Vertex(glm::vec3(0, 0.5f, 0), n, {t, 1});
    }
    for (int k = 0; k < segments; ++k) {
        uint32_t i = static_cast<uint32_t>(k * 2);
        b.Triangle(i, i + 1, i + 2);
    }
    glm::vec3 down(0, -1, 0);
    uint32_t center = b.Vertex({0, -0.5f, 0}, down, {0.5f, 0.5f});
    uint32_t first = static_cast<uint32_t>(b.data.VertexCount());
    for (int k = 0; k <= segments; ++k) {
        float angle = 2.0f * Pi * static_cast<float>(k) / segments;
        glm::vec3 p(std::cos(angle) * 0.5f, -0.5f, std::sin(angle) * 0.5f);
        b.Vertex(p, down, {p.x + 0.5f, p.z + 0.5f});
    }
    for (int k = 0; k < segments; ++k) {
        b.Triangle(center, first + static_cast<uint32_t>(k), first + static_cast<uint32_t>(k) + 1);
    }
    b.FixWinding();
    return std::move(b.data);
}

}

MeshData BuildPrimitive(Primitive primitive) {
    switch (primitive) {
        case Primitive::Cube: return BuildCube();
        case Primitive::Sphere: return BuildSphere();
        case Primitive::Plane: return BuildPlane();
        case Primitive::Cylinder: return BuildCylinder();
        case Primitive::Cone: return BuildCone();
        default: return {};
    }
}

}
