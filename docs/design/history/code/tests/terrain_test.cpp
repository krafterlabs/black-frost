#include <cstdio>
#include <cstdlib>
#include <cstring>

#include "procedural/terrain.hpp"

namespace {

void check(bool condition, const char* message) {
    if (!condition) {
        std::fprintf(stderr, "FAIL: %s\n", message);
        std::exit(1);
    }
}

}  // namespace

int main() {
    const procedural::TerrainGenerator generator(7);
    const procedural::Chunk a = generator.chunk(2, -3, 48.0f, 16, 4);
    const procedural::Chunk b = generator.chunk(2, -3, 48.0f, 16, 4);
    check(a.mesh.vertices.size() == 17u * 17u, "vertex count");
    check(a.mesh.indices.size() == 16u * 16u * 6u, "index count");
    check(std::memcmp(a.mesh.vertices.data(), b.mesh.vertices.data(),
                      a.mesh.vertices.size() * sizeof(procedural::Vertex)) == 0,
          "same seed, same terrain");
    check(a.minimum.y <= a.maximum.y, "bounds");
    // Neighbouring chunks share their edge, so there are no cracks.
    const procedural::Chunk right = generator.chunk(3, -3, 48.0f, 16, 4);
    check(a.mesh.vertices[16].position == right.mesh.vertices[0].position, "shared edge");
    check(a.mesh.vertices[16].normal == right.mesh.vertices[0].normal, "shared normal");
    std::puts("terrain: ok");
    return 0;
}
