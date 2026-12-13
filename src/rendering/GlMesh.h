#pragma once
#include "GlObject.h"
#include "GlBuffer.h"
#include <vector>

class GlMesh : GlObject
{
public:
    void create();
    void release();
    void draw(int instance = 0);

public:
    static GlMesh* Sphere(float radius = 1.f, int sectors = 16, int stacks = 8);
    static GlMesh* ScreenQuad();
    static GlMesh* Plane(float scale);
    static GlMesh* Cube(float size = 1.0f);
    static GlMesh* Cylinder(float radius = 1.0f, float height = 2.0f, int sectors = 16);

    static GlMesh* FromData(
        const std::vector<float>& positions,
        const std::vector<float>& normals,
        const std::vector<unsigned int>& indices,
        bool elasticDynamic = false);

    unsigned int getPositionVBO() const { return vbo.getId(); }
    unsigned int getNormalVBO() const { return nbo.getId(); }

private:
    GlBuffer vbo;
    GlBuffer ibo;
    GlBuffer nbo;
    bool    hasNormals = false;
    int     count;
};
