#pragma once
#include <glm.hpp>
#include <vector>
#include <cstdint>

struct TetVertex
{
    glm::vec3 position;
};

struct Tetrahedron
{
    uint32_t v[4];
};

struct TriFace
{
    uint32_t v[3];
};

struct TetMeshData
{
    std::vector<TetVertex>   vertices;
    std::vector<Tetrahedron> tetrahedra;
    std::vector<TriFace>     surfaceFaces;
};
