#include "tmiv.hh"
#include "patchdata.hh"
#include "utils.hh"

#include <synth/defs.hh>
#include <glm/gtc/matrix_transform.hpp>
#include <glm/gtx/quaternion.hpp>

#include <TMIV/MivBitstream/AccessUnitDelimiterRBSP.h>
#include <TMIV/MivBitstream/AtlasAdaptationParameterSetRBSP.h>
#include <TMIV/MivBitstream/AtlasFrameParameterSetRBSP.h>
#include <TMIV/MivBitstream/AtlasObjectAssociation.h>
#include <TMIV/MivBitstream/AtlasSequenceParameterSetRBSP.h>
#include <TMIV/MivBitstream/AtlasTileLayerRBSP.h>
#include <TMIV/MivBitstream/CommonAtlasFrameRBSP.h>
#include <TMIV/MivBitstream/DepthOccupancyTransform.h>
#include <TMIV/MivBitstream/GeometryUpscalingParameters.h>
#include <TMIV/MivBitstream/PackedIndependentRegions.h>
#include <TMIV/MivBitstream/SceneObjectInformation.h>
#include <TMIV/MivBitstream/SeiRBSP.h>
#include <TMIV/MivBitstream/V3cSampleStreamFormat.h>
#include <TMIV/MivBitstream/V3cUnit.h>
#include <TMIV/MivBitstream/ViewingSpace.h>
#include <TMIV/MivBitstream/ViewingSpaceHandling.h>
#include <TMIV/MivBitstream/VuiParameters.h>

#include <cstring>
#include <fstream>
#include <iostream>
#include <optional>
#include <sstream>
#include <stdexcept>
#include <variant>
#include <vector>

#pragma warning (disable: 4267)

using namespace TMIV::MivBitstream;

// Parser from TMIV repository's Parser subdirectory.
class Parser
{
public:
    explicit Parser(std::ostream &log)
        : m_log{log}
    {}

    void parseV3cSampleStream(std::istream &stream)
    {
        const auto ssvh = SampleStreamV3cHeader::decodeFrom(stream);
        m_log << ssvh;

        while (stream.peek(), !stream.eof())
        {
            const auto ssvu = SampleStreamV3cUnit::decodeFrom(stream, ssvh);
            m_log << '\n' << std::string(100, '=') << '\n' << ssvu;
            std::istringstream substream{ssvu.ssvu_v3c_unit()};
            parseV3cUnit(substream, ssvu.ssvu_v3c_unit_size());
        }

        m_log << '\n' << std::string(100, '=') << '\n';
    }

    void parseV3cUnit(std::istream &stream, size_t numBytesInV3CUnit)
    {
        auto vu = V3cUnit::decodeFrom(stream, numBytesInV3CUnit);
        m_log << vu.v3c_unit_header();
        m_vuh = vu.v3c_unit_header();
        std::visit([this](const auto &x) { parseV3cUnitPayload(x); },
                   vu.v3c_unit_payload().payload());
    }

    void parseV3cUnitPayload(const std::monostate & /* unused */) {}

    void parseV3cUnitPayload(const V3cParameterSet &vps)
    {
        m_log << vps;
        m_vps = vps;
    }

    void parseV3cUnitPayload(const AtlasSubBitstream &asb)
    {
        m_log << asb.sample_stream_nal_header();

        for (const auto &nu : asb.nal_units())
        {
            parseNalUnit(nu);
        }
    }

    void parseV3cUnitPayload(const VideoSubBitstream & /* unused */) {}

    void parseNalUnit(const NalUnit &nu)
    {
        m_log << '\n' << std::string(100, '-') << '\n' << nu;
        std::istringstream stream{nu.rbsp()};
        if (nu.nal_unit_header().nal_unit_type() < NalUnitType::NAL_ASPS)
        {
            return parseAtl(stream, nu.nal_unit_header());
        }
        switch (nu.nal_unit_header().nal_unit_type())
        {
            case NalUnitType::NAL_ASPS: return parseAsps(stream);
            case NalUnitType::NAL_AFPS: return parseAfps(stream);
            case NalUnitType::NAL_AUD:
            case NalUnitType::NAL_V3C_AUD: return parseAud(stream);
            case NalUnitType::NAL_EOS:
            case NalUnitType::NAL_EOB:
            case NalUnitType::NAL_FD: return;
            case NalUnitType::NAL_PREFIX_NSEI:
            case NalUnitType::NAL_SUFFIX_NSEI:
            case NalUnitType::NAL_PREFIX_ESEI:
            case NalUnitType::NAL_SUFFIX_ESEI:return parseSei(stream, nu.nal_unit_header().nal_unit_type());
            case NalUnitType::NAL_AAPS: return parseAaps(stream);
            case NalUnitType::NAL_CASPS: return parseCasps(stream);
            case NalUnitType::NAL_CAF_TRIAL:
            case NalUnitType::NAL_CAF_IDR: return parseCaf(stream, nu.nal_unit_header());
            default: std::cout << "Unknown NAL unit:\n" << nu;
        }
    }

    void parseAtl(std::istream &stream, const NalUnitHeader &nuh)
    {
        const auto atl = AtlasTileLayerRBSP::decodeFrom(stream, nuh, m_aspsV, m_afpsV);
        m_atlV.push_back(atl); // FIXME: Surely this needs some sort of reordering/ID lookup?
        m_log << atl;
    }

    void parseAsps(std::istream &stream)
    {
        const auto asps = AtlasSequenceParameterSetRBSP::decodeFrom(stream);//, *m_vuh, m_vps);
        m_log << asps;
        for (auto &x : m_aspsV)
        {
            if (x.asps_atlas_sequence_parameter_set_id() ==
                asps.asps_atlas_sequence_parameter_set_id())
            {
                x = asps;
                return;
            }
        }
        m_aspsV.push_back(asps);
    }

    void parseAfps(std::istream &stream)
    {
        const auto afps = AtlasFrameParameterSetRBSP::decodeFrom(stream, m_aspsV);
        m_log << afps;
        for (auto &x : m_afpsV)
        {
            if (x.afps_atlas_frame_parameter_set_id() == afps.afps_atlas_frame_parameter_set_id())
            {
                x = afps;
                return;
            }
        }
        m_afpsV.push_back(afps);
    }

    void parseAud(std::istream &stream)
    {
        const auto aud = AccessUnitDelimiterRBSP::decodeFrom(stream);
        m_log << aud;
    }

    void parseSei(std::istream &stream, NalUnitType nut)
    {
        const auto sei = SeiRBSP::decodeFrom(stream, nut);
        for (const auto &message : sei.messages())
        {
            parseSeiMessage(message);
        }
    }

    void parseAaps(std::istream &stream)
    {
        const auto aaps = AtlasAdaptationParameterSetRBSP::decodeFrom(stream);
        m_log << aaps;
        if (aaps.aaps_log2_max_afoc_present_flag())
        {
            m_maxCommonAtlasFrmOrderCntLsb =
                1U << (aaps.aaps_log2_max_atlas_frame_order_cnt_lsb_minus4() + 4U);
        }
    }

    void parseCasps(std::istream &stream)
    {
        const auto casps = CommonAtlasSequenceParameterSetRBSP::decodeFrom(stream);
        m_log << casps;
        for (auto &x : m_caspsV)
        {
            if (x.casps_common_atlas_sequence_parameter_set_id() ==
                casps.casps_common_atlas_sequence_parameter_set_id())
            {
                x = casps;
                return;
            }
        }
        m_caspsV.push_back(casps);
        m_maxCommonAtlasFrmOrderCntLsb =
            1U << (casps.casps_log2_max_common_atlas_frame_order_cnt_lsb_minus4() + 4U);
    }

    void parseCaf(std::istream &stream, const NalUnitHeader &nuh)
    {
        const auto caf = CommonAtlasFrameRBSP::decodeFrom(
            stream, nuh, m_caspsV, m_maxCommonAtlasFrmOrderCntLsb);
        m_cafV.push_back(caf);
        caf.printTo(m_log, m_caspsV);
    }

    void parseSeiMessage(const SeiMessage &message)
    {
        m_log << message;
        /*
        std::istringstream           stream{message.payload()};
        TMIV::Common::InputBitstream bitstream{stream};

        switch (message.payloadType())
        {
            case PayloadType::atlas_object_association:
                return parseAtlasObjectAssociationSei(bitstream);
            case PayloadType::geometry_upscaling_parameters:
                return parseGeometryUpscalingParametersSei(bitstream);
            case PayloadType::packed_independent_regions:
                return parsePackedIndependentRegionSei(bitstream);
            case PayloadType::rec_viewport: return parseRecViewportSei(bitstream);
            case PayloadType::scene_object_information:
                return parseSceneObjectInformationSei(bitstream);
            case PayloadType::viewing_space: return parseViewingSpaceSei(bitstream);
            case PayloadType::viewing_space_handling:
                return parseViewingSpaceHandlingSei(bitstream);
            default: std::cout << "Unknown SEI message:\n" << message;
        }
        */
    }

#if 0
    void parseAtlasObjectAssociationSei(TMIV::Common::InputBitstream &bitstream)
    {
        const auto aoa = AtlasObjectAssociation::decodeFrom(bitstream);
        m_log << aoa;
    }

    void parseGeometryUpscalingParametersSei(TMIV::Common::InputBitstream &bitstream)
    {
        const auto gup = GeometryUpscalingParameters::decodeFrom(bitstream);
        m_log << gup;
    }

    void parsePackedIndependentRegionSei(TMIV::Common::InputBitstream &bitstream)
    {
        const auto pir = PackedIndependentRegions::decodeFrom(bitstream);
        m_log << pir;
    }

    void parseRecViewportSei(TMIV::Common::InputBitstream &bitstream)
    {
        const auto rv = RecViewport::decodeFrom(bitstream);
        m_log << rv;
    }

    void parseSceneObjectInformationSei(TMIV::Common::InputBitstream &bitstream)
    {
        const auto soi = SceneObjectInformation::decodeFrom(bitstream);
        m_log << soi;
    }

    void parseViewingSpaceSei(TMIV::Common::InputBitstream &bitstream)
    {
        const auto vs = ViewingSpace::decodeFrom(bitstream);
        m_log << vs;
    }

    void parseViewingSpaceHandlingSei(TMIV::Common::InputBitstream &bitstream)
    {
        const auto vsh = ViewingSpaceHandling::decodeFrom(bitstream);
        m_log << vsh;
    }
#endif

public:
    std::vector<CommonAtlasSequenceParameterSetRBSP> m_caspsV;
    std::vector<AtlasSequenceParameterSetRBSP>       m_aspsV;
    std::vector<AtlasFrameParameterSetRBSP>          m_afpsV;
    std::vector<AtlasTileLayerRBSP>                  m_atlV;
    std::vector<CommonAtlasFrameRBSP>                m_cafV;
    std::optional<V3cUnitHeader>                     m_vuh;
    V3cParameterSet                                  m_vps;
    unsigned                                         m_maxCommonAtlasFrmOrderCntLsb{};

private:
    std::ostream &m_log;
};

struct Camera
{
    glm::ivec2                      size;
    PatchData::Projection           projection;
    float                           phi0, theta0, dphi_du, dtheta_dv;
    glm::vec2                       perspFocal;
    glm::vec2                       perspCenter;
    int                             depthMode; // 1=inverse, 5=linear
    float                           depthRange[2]; // near, far
    glm::mat4                       viewToWorld;
};

#if 0
static void drawRect(const glm::ivec2 topLeft, const glm::ivec2 size)
{
    using namespace glm;

    const ivec2 dim{1080};
    const vec2  scale{1.0f / 10.0f, 1.0f / 20.0f};;
    const ivec2 res = ivec2(vec2(dim) * scale);
    const ivec2 tl = ivec2(vec2(topLeft) * scale);
    const ivec2 br = ivec2(vec2(topLeft + size) * scale);

    for (int y = 0; y < res.y; ++y)
    {
        for (int x = 0; x < res.x; ++x)
        {
            char ch = ' ';
            if (x == 0 || x == res.x - 1)
            {
                ch = '|';
            }
            if (y == 0 || y == res.y - 1)
            {
                ch = (ch == ' ' ? '-' : '+');
            }
            if (x >= tl.x && y >= tl.y && x < br.x && y < br.y)
            {
                ch = '8';
            }
            std::cout << ch;
        }
        std::cout << std::endl;
    }
}
#endif

static Gops processData(Parser& tmiv, float worldScale)
{
    using namespace std;
    using namespace glm;

    Gops gops;

    // TODO: Read frame rate from metadata.

    if (!tmiv.m_caspsV.empty())
    {
        const auto& casps = tmiv.m_caspsV.front();
        if (casps.casps_miv_extension().casme_vui_params_present_flag())
        {
            cout << "Time scale: " << casps.casps_miv_extension().vui_parameters().vui_time_scale()
                << "\nUnits in tick: "
                << casps.casps_miv_extension().vui_parameters().vui_num_units_in_tick() << endl;
        }
    }

    // Common data.
    for (size_t i = 0; i < tmiv.m_caspsV.size(); ++i)
    {
        cout << "\nCommon Atlas Sequence PS (index " << i << ")" << endl;
        cout << tmiv.m_caspsV[i];
    }

    cout << tmiv.m_cafV.size() << " common atlas frames\n";

    std::map<ViewId, size_t> viewIdToIndex;
    struct CommonFrame
    {
        vector<Camera> cameras;
    };
    vector<CommonFrame> commonFrames;

    for (const auto& caf : tmiv.m_cafV)
    {
        const size_t cafIndex = (&caf - &tmiv.m_cafV[0]);

        cout << "\nCommon Atlas Frame " << cafIndex << endl;
        const auto& miv = caf.caf_miv_extension();
        miv.printTo(cout,
                    caspsById(tmiv.m_caspsV, caf.caf_common_atlas_sequence_parameter_set_id()));

        if (cafIndex == 0)
        {
            CommonFrame& commonFrame = commonFrames.emplace_back();
            const auto& viewParamsList = caf.caf_miv_extension().miv_view_params_list();

            for (uint16_t viewIndex = 0; viewIndex <= viewParamsList.mvp_num_views_minus1(); ++viewIndex)
            {
                const auto viewId = viewParamsList.mvp_view_id(viewIndex);

                viewIdToIndex[viewId] = viewIndex;

                cout << "View ID " << viewId << "\n";

                const auto& extrinsics = viewParamsList.camera_extrinsics(viewIndex);

                vec3 pos = { extrinsics.ce_view_pos_x(),
                            extrinsics.ce_view_pos_y(),
                            extrinsics.ce_view_pos_z() };
                cout << "  Position: " << pos.x << ", " << pos.y << ", " << pos.z << endl;

                const float QUAT_NORM = float(1 << 30);

                vec3 quat = { float(extrinsics.ce_view_quat_x()) / QUAT_NORM,
                             float(extrinsics.ce_view_quat_y()) / QUAT_NORM,
                             float(extrinsics.ce_view_quat_z()) / QUAT_NORM };
                cout << "  Orientation: " << quat.x << " " << quat.y << " " << quat.z << endl;

                const auto& intrinsics = viewParamsList.camera_intrinsics(viewIndex);

                mat4 viewToWorld =
                    translate(mat4(1.0f), pos) *
                    mat4_cast(fquat(
                        std::sqrt(std::max(
                            0.0f, 1.0f - quat.x * quat.x - quat.y * quat.y - quat.z * quat.z)),
                        quat.x,
                        quat.y,
                        quat.z));

                const DepthQuantization& depthQnt = viewParamsList.depth_quantization(viewIndex);
                assert(depthQnt.dq_quantization_law() == 4); // only linear is supported

                cout << "  Depth range: " << depthQnt.dq_linear_near() << " ... "
                    << depthQnt.dq_linear_far() << "\n";
                float depthRange[2] = {depthQnt.dq_linear_near(), depthQnt.dq_linear_far()};
                int depthMode = depthQnt.dq_quantization_law() + 1;

                // Projection type.
                assert(intrinsics.ci_cam_type() != CiCamType::orthographic); // not implemented presently

                const ivec2 projPlaneSize = ivec2(intrinsics.ci_projection_plane_width_minus1() + 1,
                    intrinsics.ci_projection_plane_height_minus1() + 1);

                cout << "  Projection plane: " << projPlaneSize.x << " x " << projPlaneSize.y << endl;

                if (intrinsics.ci_cam_type() == CiCamType::perspective)
                {
                    commonFrame.cameras.push_back(
                        Camera{ projPlaneSize,
                               PatchData::PERSPECTIVE,
                               0, 0, 0, 0,
                               {vec2(intrinsics.ci_perspective_focal_hor(),
                                     intrinsics.ci_perspective_focal_ver())},
                               {vec2(intrinsics.ci_perspective_center_hor(),
                                     intrinsics.ci_perspective_center_ver())},
                               depthMode,
                               {depthRange[0], depthRange[1]},
                               viewToWorld});

                    cout << "  Focal: " << intrinsics.ci_perspective_focal_hor() << ", "
                        << intrinsics.ci_perspective_focal_ver() << endl
                        << "  Center: " << intrinsics.ci_perspective_center_hor() << ", "
                        << intrinsics.ci_perspective_center_ver() << endl;
                }
                else if (intrinsics.ci_cam_type() == CiCamType::equirectangular)
                {
                    commonFrame.cameras.push_back(
                        Camera{ projPlaneSize,
                               PatchData::ERP,
                               intrinsics.ci_erp_phi_max(),
                               intrinsics.ci_erp_theta_max(),
                               -(intrinsics.ci_erp_phi_max() - intrinsics.ci_erp_phi_min()),
                               -(intrinsics.ci_erp_theta_max() - intrinsics.ci_erp_theta_min()),
                               {},
                               {},
                               depthMode,
                               {depthRange[0], depthRange[1]},
                               viewToWorld});
                }
            }
        }
        else
        {
            commonFrames.push_back(commonFrames.back());

            if (miv.came_update_depth_quantization_flag())
            {
                const auto& udq = miv.miv_view_params_update_depth_quantization();
                for (size_t i = 0; i <= udq.mvpudq_num_view_updates_minus1(); i++)
                {
                    auto& camera = commonFrames.back().cameras[udq.mvpudq_view_idx(i)];

                    camera.depthRange[0] = udq.depth_quantization(i).dq_linear_near();
                    camera.depthRange[1] = udq.depth_quantization(i).dq_linear_far();
                }
            }
        }
    }

#if 0
    for (size_t aspsIdx = 0; aspsIdx < tmiv.m_aspsV.size(); ++aspsIdx)
    {
        const auto& aseqPs = tmiv.m_aspsV[aspsIdx];
        cout << "\nAtlas Sequence PS " << aspsIdx << endl;
        cout << aseqPs;
    }

    for (size_t i = 0; i < tmiv.m_afpsV.size(); ++i)
    {
        const auto& afps = tmiv.m_afpsV[i];
        cout << "\nAtlas Frame PS " << i << endl;
        cout << afps;
    }
#endif

#if 0
    for (size_t i = 0; i < tmiv.m_atlV.size(); ++i)
    {
        const auto& atl = tmiv.m_atlV[i];
        cout << "\nAtlas Tile Layer " << i << endl;
        //cout << atl;
        cout << "  Atlas Frame PS ID: " << unsigned(atl.atlas_tile_header().ath_atlas_frame_parameter_set_id())
            << "\n  Patch count: " << atl.atlas_tile_data_unit().atduTotalNumberOfPatches() << endl;
    }
#endif

    const size_t atlasCount = tmiv.m_vps.vps_atlas_count_minus1() + 1;

    vector<ivec2> geometryPackingOrigin(atlasCount);
    vector<ivec2> texturePackingOrigin(atlasCount);

    for (size_t i = 0; i < atlasCount; i++)
    {
        const auto aid = tmiv.m_vps.vps_atlas_id(i);
        if (tmiv.m_vps.vps_packed_video_present_flag(aid))
        {
            const auto& packInfo = tmiv.m_vps.packing_information(aid);

            // We assume a specific format.
            assert(packInfo.pin_geometry_present_flag());
            assert(packInfo.pin_attribute_present_flag());
            assert(packInfo.pin_attribute_count() == 1);
            assert(packInfo.pin_attribute_type_id(0) == AiAttributeTypeId::ATTR_TEXTURE);
            assert(packInfo.pin_regions_count_minus1() == 1); // 2 regions

            assert(packInfo.pin_region_attr_index(0) == 0); // texture
            assert(!packInfo.pin_region_rotation_flag(0));
            assert(packInfo.pin_region_type_id_minus2(0) == 2); // ???

            assert(!packInfo.pin_region_rotation_flag(1));
            assert(packInfo.pin_region_type_id_minus2(1) == 1); // ???

            texturePackingOrigin[i] = ivec2{ packInfo.pin_region_top_left_x(0), packInfo.pin_region_top_left_y(0) };
            geometryPackingOrigin[i] = ivec2{ packInfo.pin_region_top_left_x(1), packInfo.pin_region_top_left_y(1) };
        }
    }

    const bool isGeometryScaled = tmiv.m_vps.vps_miv_extension().vme_geometry_scale_enabled_flag();
    cout << "Geometry scaling: " << isGeometryScaled << endl;
    //assert(isGeometryScaled);

    // Determine geometry scaling factors.
    vector<uvec2> atlasGeometryScale(atlasCount);
    vector<int>   patchPackingBlockSize(atlasCount);
    vector<bool>  patchSizeQuantizerInfoPresent(atlasCount);

    for (const auto& asps : tmiv.m_aspsV)
    {
        const auto& miv = asps.asps_miv_extension();
        const size_t id = asps.asps_atlas_sequence_parameter_set_id();

        atlasGeometryScale[id] = {
            miv.asme_geometry_scale_factor_x_minus1() + 1,
            miv.asme_geometry_scale_factor_x_minus1() + 1
        };
        patchPackingBlockSize[id] = 1 << asps.asps_log2_patch_packing_block_size();

        patchSizeQuantizerInfoPresent[id] = asps.asps_patch_size_quantizer_present_flag();

        cout << "Atlas " << id << "\n  Geometry scaling: " << atlasGeometryScale[id].x << "x"
            << atlasGeometryScale[id].x
            << "\n  Patch packing block size: " << patchPackingBlockSize[id]
            << "\n  Geometry packing origin: " << geometryPackingOrigin[id].x << "," << geometryPackingOrigin[id].y
            << "\n  Texture packing origin: " << texturePackingOrigin[id].x << "," << texturePackingOrigin[id].y
            << endl;
    }

    vector<uvec2> atlasResolution(atlasCount);

    for (size_t i = 0; i < atlasCount; ++i)
    {
        const auto  id = tmiv.m_vps.vps_atlas_id(i);
        atlasResolution[i] = { tmiv.m_vps.vps_frame_width(id),
                              tmiv.m_vps.vps_frame_height(id) };

        cout << "Atlas ID " << id << " (index " << i << ")\n  Resolution: " << atlasResolution[i].x
            << " x " << atlasResolution[i].y << endl;

        const auto  atlasId = tmiv.m_vps.vps_atlas_id(i);
        const auto& attrInfo = tmiv.m_vps.attribute_information(atlasId);

        // Check that the format is as expected.
        //assert(tmiv.m_vps.vps_geometry_video_present_flag(atlasId));
        //assert(tmiv.m_vps.vps_attribute_video_present_flag(atlasId));
        //assert(attrInfo.ai_attribute_count() == 1);
        //assert(attrInfo.ai_attribute_type_id(0) == AiAttributeTypeId::ATTR_TEXTURE);
    }

    const mat4 worldToHMD =
        /*rotate(mat4(1.0f), radians(-90.0f), vec3(1, 0, 0)) * */ scale(mat4(1.0f), vec3(worldScale));

    Gop* gop = NULL;

    vector<int> currentAtlasGop(atlasCount);
    for (auto& gopIndex : currentAtlasGop)
    {
        gopIndex = -1;
    }

    for (const auto& atl : tmiv.m_atlV)
    {
        //std::cout << atl;

        const auto& atHeader = atl.atlas_tile_header();
        const auto& atData = atl.atlas_tile_data_unit();

        const unsigned int atlasId = atHeader.ath_atlas_frame_parameter_set_id();
        const size_t       atlasPatchCount = atData.atduTotalNumberOfPatches();

        cout << "Atlas tile header ID: " << int(atHeader.ath_id()) << " AFPS: " << atlasId
            << " AAPS: " << int(atHeader.ath_atlas_adaptation_parameter_set_id()) << endl;
        cout << "  Number of patches: " << atlasPatchCount << endl;

#if 0
        // AAPS (atlas adaptation param set) defines coordinate axes and units.
        const auto& adaptPs = tmiv.m_aapsV[atHeader.ath_atlas_adaptation_parameter_set_id()];
        assert(adaptPs.aaps_atlas_adaptation_parameter_set_id() ==
            atHeader.ath_atlas_adaptation_parameter_set_id());
        const auto& vui = adaptPs.aaps_miv_extension().vui_parameters();
        const auto& coords = vui.coordinate_system_parameters();

        cout << "  Num units in tick: " << vui.vui_num_units_in_tick()
            << "\n  Time scale: " << vui.vui_time_scale() << endl;

        cout << "  Coordinate system:"
            "\n    Forward axis: "
            << int(coords.cas_forward_axis())
            << "\n    Delta left axis: " << int(coords.cas_delta_left_axis_minus1() + 1)
            << "\n    Forward sign: " << coords.cas_forward_sign()
            << "\n    Left sign: " << coords.cas_left_sign()
            << "\n    Up sign: " << coords.cas_up_sign() << endl;
#endif

        unsigned int gopIndex = ++currentAtlasGop[atlasId];
        if (gopIndex >= gops.size())
        {
            gops.resize(gopIndex + 1);
        }
        cout << "  GOP index: " << gopIndex << endl;
        gop = &gops[gopIndex];

        const CommonFrame& commonFrame = commonFrames.at(gopIndex);

        gop->atlasResolution = atlasResolution;
        gop->atlasGeometryScale = atlasGeometryScale;

        const size_t patchBaseIndex = gop->patches.size();
        gop->patches.resize(patchBaseIndex + atlasPatchCount);

        // Quantization parameters.
        const auto offsetDQuantizer = 1U << atHeader.ath_pos_min_d_quantizer();
        uvec2 patchQuant = { patchPackingBlockSize[atlasId], patchPackingBlockSize[atlasId] };
        if (patchSizeQuantizerInfoPresent[atlasId])
        {
            patchQuant = { 1 << atHeader.ath_patch_size_x_info_quantizer(),
                          1 << atHeader.ath_patch_size_y_info_quantizer() };
        }

        for (size_t patchIndex = 0; patchIndex < atlasPatchCount; ++patchIndex)
        {
            const auto& patchInfo = atData.patch_information_data(patchIndex);

            const auto& pdu = patchInfo.patch_data_unit();

            const ViewId viewId = pdu.pdu_projection_id(); //.pdu_view_idx();
            const auto viewIndex = viewIdToIndex.find(viewId);
            assert(viewIndex != viewIdToIndex.end());
            const auto& camera = commonFrame.cameras[viewIndex->second];

            const uvec2 pos = uvec2(pdu.pdu_2d_pos_x(), pdu.pdu_2d_pos_y()) *
                uvec2(patchPackingBlockSize[atlasId]);

            const uvec2 size =
                uvec2{ pdu.pdu_2d_size_x_minus1() + 1, pdu.pdu_2d_size_y_minus1() + 1 } *patchQuant;

            const uvec2 patchAtlasSize = size;
            ivec2       posInView;
            uvec2       patchSize = size; // TODO: Not specified in the metadata any more?

            assert(pdu.pdu_3d_offset_d() == 0); // TODO: Depth offset is not supported.

            const Rect atlasRect{ pos, {patchAtlasSize[0], patchAtlasSize[1]} };

            Rect geometryRect = atlasRect;
            geometryRect.topLeft += geometryPackingOrigin[atlasId];

            Rect textureRect = atlasRect;
            textureRect.topLeft += texturePackingOrigin[atlasId];

            ivec2 clipRectPos = { pdu.pdu_3d_offset_u(), pdu.pdu_3d_offset_v() };

            const auto rotation = pdu.pdu_orientation_index();

            // Getting atlas UV from mesh vertex XY.
            vec4 geometryTransform{ atlasRect.topLeft.x + float(atlasRect.size.x) * 0.5f,
                                   atlasRect.topLeft.y + float(atlasRect.size.y) * 0.5f,
                                   atlasRect.size.x - 1,
                                   atlasRect.size.y - 1 };

            uint32_t geometryRotateFlags = 0u;
            uint32_t colorRotateFlags = 0u;

            // Oops, unsupported rotation.
            assert(rotation == FlexiblePatchOrientation::FPO_NULL ||
                rotation == FlexiblePatchOrientation::FPO_ROT270);

            posInView = ivec2(pdu.pdu_3d_offset_u(), pdu.pdu_3d_offset_v());

            if (rotation == FlexiblePatchOrientation::FPO_ROT270)
            {
                geometryRotateFlags = 1u;
                patchSize = { size.y, size.x };
            }

#if 1
            cout << "Patch " << patchIndex << " of atlas " << atlasId << " in view ID " << viewId
                << "\n  Pos: " << pos.x << "," << pos.y << " Size: " << size.x << "," << size.y
                << "\n  PosInView: " << posInView.x << "," << posInView.y
                << " SizeInView: " << patchSize.x << "," << patchSize.y
                << "\n  Rotation: " << rotation
                << "\n  3D offset: " << pdu.pdu_3d_offset_u() << "," << pdu.pdu_3d_offset_v()
                << "\n  Geometry: " << geometryRect.topLeft.x << "," << geometryRect.topLeft.y
                << " " << geometryRect.size.x << "x" << geometryRect.size.y
                << "\n  Texture: " << textureRect.topLeft.x << "," << textureRect.topLeft.y
                << " " << textureRect.size.x << "x" << textureRect.size.y
                << endl;
            // drawRect(posInView, patchSize);
#endif

            uvec4 flags{ geometryRotateFlags, colorRotateFlags, 0, 0 };
            memcpy(&flags.z, &camera.depthRange[0], 4); // store as float
            memcpy(&flags.w, &camera.depthRange[1], 4); // store as float

            vec4 patchParams{};
            vec2 psFocal{};
            vec2 psCenter{};
            mat4 meshToView{ 1.0f };

            assert(posInView.x >= 0);
            assert(posInView.y >= 0);
            assert(posInView.x + patchSize.x <= unsigned(camera.size.x));
            assert(posInView.y + patchSize.y <= unsigned(camera.size.y));

            if (camera.projection == PatchData::ERP)
            {
                const float normPhi[2] = { float(posInView.x) / float(camera.size.x),
                                          float(posInView.x + patchSize.x) / float(camera.size.x) };

                const float normTheta[2] = { float(posInView.y) / float(camera.size.y),
                                            float(posInView.y + patchSize.y) /
                                                float(camera.size.y) };

                patchParams = { camera.phi0, camera.theta0, camera.dphi_du, camera.dtheta_dv };

                // Scaling UVs to the part of the view covered by the patch.
                psFocal = { normPhi[0], normTheta[0] };
                psCenter = { normPhi[1], normTheta[1] };
            }
            else
            {
                psFocal = camera.perspFocal;
                psCenter = camera.perspCenter;
                patchParams = { posInView.x, posInView.y, patchSize.x, patchSize.y };
            }

            mat4 meshToHMD = worldToHMD * camera.viewToWorld * meshToView;

            gop->patches[patchBaseIndex + patchIndex] =
                PatchData{ geometryRect,
                          textureRect,
                          clipRectPos,
                          {camera.projection, atlasId, 0, 0},
                          geometryTransform,
                          patchParams,
                          meshToHMD,
                          flags,
                          {psFocal.x, psFocal.y, psCenter.x, psCenter.y},
                          camera.size,
                          camera.depthMode };
        }
    }

#if 0
    size_t frameIndex = 0;
    for (auto& gop : gops)
    {
        gop.frameIndex = frameIndex;
        frameIndex += 32; // ??? - is there still a fixed GOP size?
    }
#endif

    return gops;
}

Gops parseMivBitstream(std::istream &input, float worldScale)
{
    std::ostringstream logOutput;
    Parser tmiv(logOutput);
    tmiv.parseV3cSampleStream(input);
    return processData(tmiv, worldScale);
}

enum MivBitstreamUnitType
{
    MIV_V3C_UNIT_HEADER = 1,
    MIV_V3C_PARAMETER_SET,
    MIV_ATLAS_SEQUENCE_PARAMETER_SET,
    MIV_ATLAS_FRAME_PARAMETER_SET,
    MIV_ATLAS_TILE_LAYER,
    MIV_COMMON_ATLAS_SEQUENCE_PARAMETER_SET,
    MIV_COMMON_ATLAS_FRAME,
};

static void parseMivUnit(int unitType, const ByteArray& unitData, Parser& tmiv)
{
    // Wrap the data in an istream.
    const auto unitSize = unitData.size();
    auto buf = vectorstreambuf{ unitData };
    std::istream is{ &buf };

    switch (unitType)
    {
    case MIV_V3C_UNIT_HEADER:
        tmiv.m_vuh = V3cUnitHeader::decodeFrom(is);
        break;

    case MIV_V3C_PARAMETER_SET:
        tmiv.m_vps = V3cParameterSet::decodeFrom(is);
        break;

    case MIV_ATLAS_SEQUENCE_PARAMETER_SET:
    case MIV_ATLAS_FRAME_PARAMETER_SET:
    case MIV_ATLAS_TILE_LAYER:
    case MIV_COMMON_ATLAS_SEQUENCE_PARAMETER_SET:
    case MIV_COMMON_ATLAS_FRAME:
    {
        auto nu = NalUnit::decodeFrom(is, unitSize);
        std::istringstream stream{ nu.rbsp() };

        if (nu.nal_unit_header().nal_unit_type() < NalUnitType::NAL_ASPS)
        {
            tmiv.m_atlV.push_back(AtlasTileLayerRBSP::decodeFrom(
                stream, nu.nal_unit_header(), tmiv.m_aspsV, tmiv.m_afpsV));
        }
        
        switch (nu.nal_unit_header().nal_unit_type())
        {
        case NalUnitType::NAL_ASPS:
        {
            tmiv.m_aspsV.push_back(AtlasSequenceParameterSetRBSP::decodeFrom(stream /*, *tmiv.m_vuh, tmiv.m_vps*/));
            break;
        }
        case NalUnitType::NAL_AFPS:
        {
            tmiv.m_afpsV.push_back(AtlasFrameParameterSetRBSP::decodeFrom(stream, tmiv.m_aspsV));
            break;
        }

        //case NalUnitType::NAL_AUD:
        //case NalUnitType::NAL_V3C_AUD: return parseAud(stream);
        //case NalUnitType::NAL_EOS:
        //case NalUnitType::NAL_EOB:
        //case NalUnitType::NAL_FD: return;
        //case NalUnitType::NAL_PREFIX_NSEI:
        //case NalUnitType::NAL_SUFFIX_NSEI:
        //case NalUnitType::NAL_PREFIX_ESEI:
        //case NalUnitType::NAL_SUFFIX_ESEI:return parseSei(stream, nu.nal_unit_header().nal_unit_type());
        //case NalUnitType::NAL_AAPS: return parseAaps(stream);

        case NalUnitType::NAL_CASPS:
        {
            //parseCasps(stream);
            auto casps = CommonAtlasSequenceParameterSetRBSP::decodeFrom(stream);
            tmiv.m_caspsV.push_back(casps);
            tmiv.m_maxCommonAtlasFrmOrderCntLsb =
                1U << (casps.casps_log2_max_common_atlas_frame_order_cnt_lsb_minus4() + 4U);
            break;
        }

        case NalUnitType::NAL_CAF_TRIAL:
        case NalUnitType::NAL_CAF_IDR:
        {
            tmiv.m_cafV.push_back(CommonAtlasFrameRBSP::decodeFrom(
                stream, nu.nal_unit_header(), tmiv.m_caspsV,
                tmiv.m_maxCommonAtlasFrmOrderCntLsb));
            break;
        }

        default:
            std::cout << "Unknown NAL unit:\n" << nu;
        }
        break;
    }

    default:
        break;
    }
}

static void parseAttributeSegment(const std::string& labelAndBase64Data, Parser &tmiv)
{
    using namespace std;
    using namespace synth;

    const auto pos = labelAndBase64Data.find('=');
    if (pos == string::npos)
    {
        return;
    }

    const string label = labelAndBase64Data.substr(0, pos);
    const string base64 = labelAndBase64Data.substr(pos + 1);

    if (label == "v3c-unit-header")
    {
        parseMivUnit(MIV_V3C_UNIT_HEADER, decodeBase64(base64), tmiv);
    }
    else if (label == "v3c-parameter-set")
    {
        parseMivUnit(MIV_V3C_PARAMETER_SET, decodeBase64(base64), tmiv);
    }
    else if (label == "v3c-atlas-data")
    {
        const auto components = splitString(base64, ',');

        const auto asps = decodeBase64(components[0]);
        const auto afps = decodeBase64(components[1]);
        const auto atl = decodeBase64(components[2]);

        parseMivUnit(MIV_ATLAS_SEQUENCE_PARAMETER_SET, asps, tmiv);
        parseMivUnit(MIV_ATLAS_FRAME_PARAMETER_SET, afps, tmiv);
        parseMivUnit(MIV_ATLAS_TILE_LAYER, atl, tmiv);
    }
    else if (label == "v3c-common-atlas-data")
    {
        const auto components = splitString(base64, ',');

        const auto casps = decodeBase64(components[0]);
        const auto caf = decodeBase64(components[1]);

        parseMivUnit(MIV_COMMON_ATLAS_SEQUENCE_PARAMETER_SET, casps, tmiv);
        parseMivUnit(MIV_COMMON_ATLAS_FRAME, caf, tmiv);
    }
}

Gops parseBase64EncodedUnits(const std::string &input, float worldScale)
{
    std::ostringstream logOutput;
    Parser tmiv(logOutput);
    for (const auto& seg : splitString(input, ';'))
    {
        parseAttributeSegment(seg, tmiv);
    }
    return processData(tmiv, worldScale);
}
