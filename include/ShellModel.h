#pragma once

#include <vector>
#include <cstdint>

struct Vertex
{
    float x, y, z;
    float nx, ny, nz;
    float u, v;
};

struct ShellMesh
{
    std::vector<Vertex> vertices;
    std::vector<uint32_t> indices;
};

struct ShellParameters
{
    float W = 2.0f;           // Whorl expansion rate (Raup: > 1, up to ~1e5 for bivalves)
    float D = 0.04f;          // Distance from coiling axis: r_in / r_out in [0, 1)
    float T = 1.15f;          // Whorl translation rate (dextral > 0, planispiral = 0, sinistral < 0)
    float S = 1.05f;          // Aperture shape ratio (height / width)
    bool bivalvePair = false; // Mirror a second symmetric valve across the aperture plane
};

class ShellGeometry
{
public:
    static ShellMesh generate(
        const ShellParameters& parameters,
        int maxTurns = 8,
        int segmentsPerTurn = 48,
        int ringSegments = 32
    );
};