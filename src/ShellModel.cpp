#include "ShellModel.h"

#include <cmath>
#include <algorithm>
#include <limits>

namespace
{
    constexpr float PI = 3.14159265358979323846f;
    constexpr float MIN_SCALE = 0.004f;
    constexpr float TARGET_SIZE = 6.0f;
    constexpr float BIVALVE_HALF_GAPE_DEG = 7.0f;

    struct Vec3
    {
        float x, y, z;
    };

    Vec3 subtract(const Vec3& a, const Vec3& b)
    {
        return {
            a.x - b.x,
            a.y - b.y,
            a.z - b.z
        };
    }

    Vec3 cross(const Vec3& a, const Vec3& b)
    {
        return {
            a.y * b.z - a.z * b.y,
            a.z * b.x - a.x * b.z,
            a.x * b.y - a.y * b.x
        };
    }

    Vec3 normalize(const Vec3& v)
    {
        float length = std::sqrt(
            v.x * v.x +
            v.y * v.y +
            v.z * v.z
        );

        if (length < 0.000001f)
            return {0.0f, 0.0f, 1.0f};

        return {
            v.x / length,
            v.y / length,
            v.z / length
        };
    }

    void appendValve(
        ShellMesh& mesh,
        float W,
        float D,
        float T,
        float S,
        int maxTurns,
        int segmentsPerTurn,
        int ringSegments,
        bool mirrored,
        float rotZRadians)
    {
        // Standard Raup (1966) parameterization normalized at the aperture (u = 0):
        //   r_out = 1.0, r_in = D  =>  r_c0 = (1 + D) / 2,  a0 = (1 - D) / 2,  b0 = a0 * S
        //   s(u) = W^u = exp(u * ln(W)), sweeping backward from u = 0 to u_min < 0
        //   r_c(u) = r_c0 * s(u),  z_c(u) = r_c0 * T * (s(u) - 1)
        const float r_c0 = 0.5f * (1.0f + D);
        const float a0 = 0.5f * (1.0f - D);
        const float b0 = a0 * S;

        const float lnW = std::log(W);
        const float uMin = std::max(
            -static_cast<float>(maxTurns),
            std::log(MIN_SCALE) / lnW
        );
        const float spanTurns = -uMin;

        const int longitudinalSegments = std::clamp(
            static_cast<int>(std::ceil(spanTurns * segmentsPerTurn)),
            128,
            420
        );

        const float cosRot = std::cos(rotZRadians);
        const float sinRot = std::sin(rotZRadians);

        const uint32_t baseVertex = static_cast<uint32_t>(mesh.vertices.size());
        const uint32_t stride = static_cast<uint32_t>(ringSegments + 1);

        const float uRepeat = std::max(1.0f, spanTurns * 0.5f);

        // Generate vertices from apex/umbo (u = uMin) to aperture (u = 0)
        for (int i = 0; i <= longitudinalSegments; ++i)
        {
            const float frac = static_cast<float>(i) / static_cast<float>(longitudinalSegments);
            const float u = uMin * (1.0f - frac);
            const float s = std::exp(lnW * u);
            const float theta = 2.0f * PI * u;

            const float rc = r_c0 * s;
            const float zc = r_c0 * T * (s - 1.0f);
            const float a = a0 * s;
            const float b = b0 * s;

            const float cosTheta = std::cos(theta);
            const float sinTheta = std::sin(theta);

            const float uvU = frac * uRepeat;

            for (int j = 0; j <= ringSegments; ++j)
            {
                const float uvV = static_cast<float>(j) / static_cast<float>(ringSegments);
                const float v = 2.0f * PI * uvV;
                const float r = rc + a * std::cos(v);

                float x = r * cosTheta;
                float y = r * sinTheta;
                const float z = zc + b * std::sin(v);

                if (mirrored)
                    y = -y;

                const float rx = x * cosRot - y * sinRot;
                const float ry = x * sinRot + y * cosRot;

                mesh.vertices.push_back({
                    rx, ry, z,
                    0.0f, 0.0f, 0.0f,
                    uvU, uvV
                });
            }
        }

        // Generate triangle indices (CCW outward normals; reversed when mirrored)
        for (int i = 0; i < longitudinalSegments; ++i)
        {
            for (int j = 0; j < ringSegments; ++j)
            {
                const uint32_t a = baseVertex + static_cast<uint32_t>(i) * stride + static_cast<uint32_t>(j);
                const uint32_t b = a + stride;
                const uint32_t c = a + 1;
                const uint32_t d = b + 1;

                if (!mirrored)
                {
                    mesh.indices.push_back(a);
                    mesh.indices.push_back(b);
                    mesh.indices.push_back(c);

                    mesh.indices.push_back(c);
                    mesh.indices.push_back(b);
                    mesh.indices.push_back(d);
                }
                else
                {
                    mesh.indices.push_back(a);
                    mesh.indices.push_back(c);
                    mesh.indices.push_back(b);

                    mesh.indices.push_back(c);
                    mesh.indices.push_back(d);
                    mesh.indices.push_back(b);
                }
            }
        }
    }

    void weldSeamNormals(
        ShellMesh& mesh,
        size_t baseVertex,
        size_t vertexCount,
        int ringSegments)
    {
        const size_t stride = static_cast<size_t>(ringSegments + 1);
        const size_t rings = vertexCount / stride;

        for (size_t i = 0; i < rings; ++i)
        {
            const size_t first = baseVertex + i * stride;
            const size_t last = first + static_cast<size_t>(ringSegments);

            const float sx = mesh.vertices[first].nx + mesh.vertices[last].nx;
            const float sy = mesh.vertices[first].ny + mesh.vertices[last].ny;
            const float sz = mesh.vertices[first].nz + mesh.vertices[last].nz;

            mesh.vertices[first].nx = sx;
            mesh.vertices[first].ny = sy;
            mesh.vertices[first].nz = sz;
            mesh.vertices[last].nx = sx;
            mesh.vertices[last].ny = sy;
            mesh.vertices[last].nz = sz;
        }
    }
}

ShellMesh ShellGeometry::generate(
    const ShellParameters& parameters,
    int maxTurns,
    int segmentsPerTurn,
    int ringSegments)
{
    ShellMesh mesh;

    maxTurns = std::max(1, maxTurns);
    segmentsPerTurn = std::max(12, segmentsPerTurn);
    ringSegments = std::max(12, ringSegments);

    const float W = std::clamp(parameters.W, 1.05f, 100000.0f);
    const float D = std::clamp(parameters.D, 0.0f, 0.90f);
    const float T = std::clamp(parameters.T, -6.0f, 6.0f);
    const float S = std::clamp(parameters.S, 0.25f, 3.0f);

    const float gapeRad = parameters.bivalvePair
        ? (BIVALVE_HALF_GAPE_DEG * PI / 180.0f)
        : 0.0f;

    appendValve(
        mesh, W, D, T, S,
        maxTurns, segmentsPerTurn, ringSegments,
        false, -gapeRad
    );
    const size_t firstValveCount = mesh.vertices.size();

    if (parameters.bivalvePair)
    {
        appendValve(
            mesh, W, D, T, S,
            maxTurns, segmentsPerTurn, ringSegments,
            true, gapeRad
        );
    }

    // Normalize bounding box so W/D/T/S change form without changing overall size
    if (!mesh.vertices.empty())
    {
        float minX = std::numeric_limits<float>::max();
        float minY = std::numeric_limits<float>::max();
        float minZ = std::numeric_limits<float>::max();
        float maxX = std::numeric_limits<float>::lowest();
        float maxY = std::numeric_limits<float>::lowest();
        float maxZ = std::numeric_limits<float>::lowest();

        for (const auto& v : mesh.vertices)
        {
            minX = std::min(minX, v.x);
            minY = std::min(minY, v.y);
            minZ = std::min(minZ, v.z);
            maxX = std::max(maxX, v.x);
            maxY = std::max(maxY, v.y);
            maxZ = std::max(maxZ, v.z);
        }

        const float cx = 0.5f * (minX + maxX);
        const float cy = 0.5f * (minY + maxY);
        const float cz = 0.5f * (minZ + maxZ);

        const float extent = std::max({maxX - minX, maxY - minY, maxZ - minZ});
        const float scale = (extent > 1e-6f) ? (TARGET_SIZE / extent) : 1.0f;

        for (auto& v : mesh.vertices)
        {
            v.x = (v.x - cx) * scale;
            v.y = (v.y - cy) * scale;
            v.z = (v.z - cz) * scale;
        }
    }

    // Calculate smooth vertex normals
    for (size_t i = 0; i < mesh.indices.size(); i += 3)
    {
        const uint32_t ia = mesh.indices[i];
        const uint32_t ib = mesh.indices[i + 1];
        const uint32_t ic = mesh.indices[i + 2];

        const Vertex& va = mesh.vertices[ia];
        const Vertex& vb = mesh.vertices[ib];
        const Vertex& vc = mesh.vertices[ic];

        const Vec3 normal = cross(
            subtract({vb.x, vb.y, vb.z}, {va.x, va.y, va.z}),
            subtract({vc.x, vc.y, vc.z}, {va.x, va.y, va.z})
        );

        for (uint32_t index : {ia, ib, ic})
        {
            mesh.vertices[index].nx += normal.x;
            mesh.vertices[index].ny += normal.y;
            mesh.vertices[index].nz += normal.z;
        }
    }

    // Average normals across the v = 0 / 2*PI seam so no crease appears
    weldSeamNormals(mesh, 0, firstValveCount, ringSegments);
    if (parameters.bivalvePair)
    {
        weldSeamNormals(
            mesh,
            firstValveCount,
            mesh.vertices.size() - firstValveCount,
            ringSegments
        );
    }

    for (auto& vertex : mesh.vertices)
    {
        const Vec3 normal = normalize({
            vertex.nx,
            vertex.ny,
            vertex.nz
        });

        vertex.nx = normal.x;
        vertex.ny = normal.y;
        vertex.nz = normal.z;
    }

    return mesh;
}