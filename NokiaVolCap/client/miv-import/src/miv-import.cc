#include "miv-import/miv-import.h"
#include "utils.hh"
#include "tmiv.hh"

#include <synth/defs.hh>
#include <glm/gtc/type_ptr.hpp>

#include <TMIV/MivBitstream/AtlasSequenceParameterSetRBSP.h>
#include <TMIV/MivBitstream/AtlasFrameParameterSetRBSP.h>
#include <TMIV/MivBitstream/AtlasTileLayerRBSP.h>
#include <TMIV/MivBitstream/CommonAtlasSequenceParameterSetRBSP.h>
#include <TMIV/MivBitstream/CommonAtlasFrameRBSP.h>

static int convertMivGopsToRenderablePatches(
    const Gops& gops, 
    struct MivAtlasData* atlasData_out,	struct MivPatchData* patches_out, int maxNumPatches)
{
    const auto& gop0 = gops.front();
    const size_t maxPatches = std::min(size_t(maxNumPatches), gop0.patches.size());

    // NOTE: We are assuming all atlases (also all types of atlases) are the same size
    // and have the same depth encoding.

    atlasData_out->width = gop0.atlasResolution[0].x;
    atlasData_out->height = gop0.atlasResolution[0].y;
    atlasData_out->depthMode = gop0.patches[0].depthMode;

    struct MivPatchData* out = patches_out;
    size_t patchIndex;
    for (patchIndex = 0; patchIndex < maxPatches; patchIndex++, out++)
    {
        const auto& patch = gop0.patches.at(patchIndex);

        out->geometryRect[0] = patch.geometryRect.topLeft.x;
        out->geometryRect[1] = patch.geometryRect.topLeft.y;
        out->geometryRect[2] = patch.geometryRect.size.x;
        out->geometryRect[3] = patch.geometryRect.size.y;

        out->textureRect[0] = patch.textureRect.topLeft.x;
        out->textureRect[1] = patch.textureRect.topLeft.y;
        out->textureRect[2] = patch.textureRect.size.x;
        out->textureRect[3] = patch.textureRect.size.y;

        out->clipRectPos[0] = patch.clipRectPos.x;
        out->clipRectPos[1] = patch.clipRectPos.y;

        // XXX: Our metadata currently specifieds a linear depth min/max range instead of disparity.
        out->disparityRange[0] = 1.0f / patch.disparityRange().first;
        out->disparityRange[1] = 1.0f / patch.disparityRange().second;

        out->projPlaneSize[0] = patch.projectionPlaneSize.x;
        out->projPlaneSize[1] = patch.projectionPlaneSize.y;

        out->perspectiveCenter[0] = patch.perspectiveCenter().x;
        out->perspectiveCenter[1] = patch.perspectiveCenter().y;

        out->perspectiveFocal[0] = patch.perspectiveFocal().x;
        out->perspectiveFocal[1] = patch.perspectiveFocal().y;

        memcpy(out->transform, glm::value_ptr(patch.meshToHMD), sizeof(float) * 16);
    }
    return int(patchIndex);
}

int MivImportBitstream(
    const void *bitstream,
    int bitstreamSize,
	struct MivAtlasData* atlasData_out,
    struct MivPatchData* patches_out,
    int maxNumPatches)
{
    const char *cdata = reinterpret_cast<const char *>(bitstream);
    const ByteArray bytes{cdata, cdata + bitstreamSize};
    auto buf = vectorstreambuf{bytes};

    std::istream is(&buf);
    Gops gops = parseMivBitstream(is);

    return convertMivGopsToRenderablePatches(gops, atlasData_out, patches_out, maxNumPatches);
}

int MivImportSDPAttributeStringWithBase64EncodedData(
    const char* sdpAttributeString,
    int sdpAttributeStringSize,
    struct MivAtlasData* atlasData_out,
    struct MivPatchData* patches_out,
    int	maxNumPatches)
{
    using namespace std;

    const string line{ sdpAttributeString, sdpAttributeString + sdpAttributeStringSize };
    const string ATTRIBUTE_PREFIX = "a=fmtp:97 ";

    if (synth::beginsWith(line, ATTRIBUTE_PREFIX))
    {
        Gops gops = parseBase64EncodedUnits(line.substr(ATTRIBUTE_PREFIX.size()));
        return convertMivGopsToRenderablePatches(gops, atlasData_out, patches_out, maxNumPatches);
    }
    
    return 0;
}
