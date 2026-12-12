#pragma once

#include <cstdint>
#include <vector>

namespace sosage {

enum class Primitive { Cube, Sphere, Plane, Cylinder, Cone, Count };

const char* PrimitiveName(Primitive primitive);

struct MeshData {
    std::vector<float> vertices;
    std::vector<uint32_t> indices;
    static constexpr int FloatsPerVertex = 8;
    size_t VertexCount() const { return vertices.size() / FloatsPerVertex; }
};

MeshData BuildPrimitive(Primitive primitive);

}
