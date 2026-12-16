#include "patchdata.hh"

#include <synth/image.hh>
#include <fmt/format.h>

static inline glm::ivec2 compMin(const glm::ivec2 &a, const glm::ivec2 &b)
{
    return {std::min(a.x, b.x), std::min(a.y, b.y)};
}

static inline glm::ivec2 compMax(const glm::ivec2 &a, const glm::ivec2 &b)
{
    return {std::max(a.x, b.x), std::max(a.y, b.y)};
}

Rect PatchData::atlasRect() const
{
    using namespace glm;

    const ivec2 a = vec2(-0.5f) * atlasScale() + atlasOffset();
    const ivec2 b = vec2(+0.5f) * atlasScale() + atlasOffset();

    return {{compMin(a, b)}, {compMax(a, b) - compMin(a, b)}};
}

std::pair<float, float> PatchData::disparityRange() const
{
    std::pair<float, float> range;
    memcpy(&range.first, &flags.z, 4);
    memcpy(&range.second, &flags.w, 4);
    return range;
}

/*----------------------------------------------------------------------------------------------*/

PatchIdMap::PatchIdMap(const std::vector<glm::uvec2> &atlasSizes, const Gop &gop)
{
    using namespace glm;

    const size_t atlasCount = atlasSizes.size();

    atlases.resize(atlasCount);

#if defined (DEBUG_PATCHIDMAP)
    std::vector<synth::Image> debugImage(atlasCount);
#endif

    for (size_t i = 0; i < atlasCount; ++i)
    {
        auto &atlas = atlases[i];
        atlas.size = atlasSizes[i] / Atlas::BLOCKSIZE;        
        atlas.data.resize(atlas.size.x * atlas.size.y);
        for (auto &u16 : atlas.data)
        {
            u16 = 0xffff;
        }

#if defined (DEBUG_PATCHIDMAP)
        debugImage[i] = synth::Image(synth::Size(atlas.size));
        debugImage[i].fill(~0u);
#endif
    }       

    for (size_t patchIndex = 0; patchIndex < gop.patches.size(); ++patchIndex)
    {
        const auto & patch      = gop.patches.at(patchIndex);
        const int    atlasId    = patch.atlasId();
        const Rect   rect       = patch.atlasRect();
        const size_t atlasWidth = atlases[atlasId].size.x;

        const uvec2 topLeft     = uvec2(rect.topLeft) / Atlas::BLOCKSIZE;
        const uvec2 bottomRight = uvec2(rect.topLeft + rect.size + ivec2(Atlas::BLOCKSIZE - 1)) / 
                                  Atlas::BLOCKSIZE;

        for (uvec2 pos = topLeft; pos.y < bottomRight.y; ++pos.y)
        {
            for (pos.x = topLeft.x; pos.x < bottomRight.x; ++pos.x)
            {
                atlases[atlasId].data[pos.y * atlasWidth + pos.x] = uint16_t(patchIndex);

#if defined (DEBUG_PATCHIDMAP)
                const int dv = patchIndex * 16;
                debugImage[atlasId].setPixel(
                    pos, synth::Color(dv & 0xff, (dv >> 8) & 0xff, (dv >> 16) & 0xff));
#endif
            }
        }
    }

#if defined (DEBUG_PATCHIDMAP)
    for (size_t i = 0; i < atlasCount; ++i)
    {
        debugImage[i].savePNG(fmt::format("gop_{}_patchidmap{}.png", (const void *) &gop, i));
    }
#endif
}

void updatePatchIdMaps(Gops &gops)
{
    // Generate patch ID maps.
    for (auto &gop : gops)
    {
        gop.patchIdMap = PatchIdMap(gop.atlasResolution, gop);
    }
}
