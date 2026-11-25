#pragma once

#ifdef _MSC_VER
#   ifdef MIV_IMPORT_EXPORTING
#       define MIV_IMPORT_PUBLIC_API    __declspec(dllexport)
#   else
#       define MIV_IMPORT_PUBLIC_API    __declspec(dllimport)
#   endif
#   define MIV_IMPORT_CALL          __cdecl
#else
#   define MIV_IMPORT_PUBLIC_API
#   define MIV_IMPORT_CALL
#endif

#ifdef __cplusplus
#	define MIV_EXTERN_C extern "C"
#else
#	define MIV_EXTERN_C
#endif

#define MIV_API(retval, name) \
	MIV_EXTERN_C MIV_IMPORT_PUBLIC_API retval MIV_IMPORT_CALL name

//-----------------------------------------------------------------------------

struct MivAtlasData
{
	int   width;
	int   height;
	int   depthMode;
};

struct MivPatchData
{
	int   geometryRect[4];
	int   textureRect[4];
	int   clipRectPos[2];
	float disparityRange[2];
	int   projPlaneSize[2];
	float perspectiveFocal[2];
	float perspectiveCenter[2];
	float transform[16];
};

MIV_API(int, MivImportBitstream) (
	const void*			 bitstream,
	int					 bitstreamSize,
	struct MivAtlasData* atlasData_out,
	struct MivPatchData* patches_out,
	int					 maxNumPatches	
);

MIV_API(int, MivImportSDPAttributeStringWithBase64EncodedData) (
	const char*			 sdpAttributeString,
	int					 sdpAttributeStringSize,
	struct MivAtlasData* atlasData_out,
	struct MivPatchData* patches_out,
	int				     maxNumPatches
);

//-----------------------------------------------------------------------------
