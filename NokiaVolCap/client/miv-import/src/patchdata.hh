#pragma once

#include <glm/mat4x4.hpp>
#include <glm/vec4.hpp>
#include <utility>
#include <vector>
#include "utils.hh"

// Note: PatchData also used as-is in the shaders (keep it aligned).
struct PatchData
{
    enum Projection
    {
        ORTHO       = 0,
        PERSPECTIVE = 1,
        ERP         = 2
    };

    Rect       geometryRect;
    Rect       textureRect;
    glm::ivec2 clipRectPos;
    glm::ivec4 meta;        // x: projection, y: atlas ID, zw: dimensions (pixels)
    glm::vec4  params1;
    glm::vec4  params2;
    glm::mat4  meshToHMD;
    glm::uvec4 flags;       // xy: flags, zw: depth range (near, far)
    glm::vec4  perspective; // xy: focal, zw: center
    glm::ivec2 projectionPlaneSize;
    int        depthMode; // 1=inverse, 5=linear

    Projection projection() const { return Projection(meta.x); }
    std::pair<float, float> disparityRange() const;
    int        atlasId() const { return meta.y; }
    glm::vec2  atlasScale() const { return {params1.z, params1.w}; }
    glm::vec2  atlasOffset() const { return {params1.x, params1.y}; }
    Rect       atlasRect() const;
    glm::vec2  perspectiveFocal() const { return { perspective.x, perspective.y }; }
    glm::vec2  perspectiveCenter() const { return { perspective.z, perspective.w }; }
};

struct Gop;

struct PatchIdMap
{
    using RG8Data = std::vector<uint16_t>;

    struct Atlas
    {
        static constexpr unsigned int BLOCKSIZE = 8; // TODO: This is dynamic; defined in MIV metadata.

        glm::uvec2 size{};
        RG8Data    data;

        inline uint16_t at(const glm::uvec2 &pos) const
        {
            return data[pos.y / BLOCKSIZE * size.x + pos.x / BLOCKSIZE];
        }

        inline void setValue(const glm::uvec2 &pos, uint16_t value)
        {
            data[pos.y / BLOCKSIZE * size.x + pos.x / BLOCKSIZE] = value;
        }

    };

    std::vector<Atlas> atlases;

    PatchIdMap() = default;
    PatchIdMap(const std::vector<glm::uvec2> &atlasSizes, const Gop &gop);
};

struct Gop
{
    std::vector<PatchData>  patches;
    std::vector<glm::uvec2> atlasResolution;
    std::vector<glm::uvec2> atlasGeometryScale;
    PatchIdMap              patchIdMap;

    Gop(size_t patchCount = 0)
        : patches(patchCount)
    {}
};

using Gops = std::vector<Gop>;

void updatePatchIdMaps(Gops &gops);
