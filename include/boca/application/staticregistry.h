 /* BoCA - BonkEnc Component Architecture
  * Copyright (C) 2007-2026 Robert Kausch <robert.kausch@freac.org>
  *
  * This program is free software; you can redistribute it and/or
  * modify it under the terms of the GNU General Public License as
  * published by the Free Software Foundation, either version 2 of
  * the License, or (at your option) any later version.
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#ifndef H_BOCA_STATIC_REGISTRY
#define H_BOCA_STATIC_REGISTRY

#include <boca/application/componentspecs.h>

namespace BoCA
{
	namespace AS
	{
		typedef Void (*StaticSpecsPopulator)(ComponentSpecs *);

		struct StaticComponentEntry
		{
			const char		*componentName;
			const char		*componentType;
			StaticSpecsPopulator	 populate;
			Void			 (*init)();
			Void			 (*cleanup)();
		};

		BOCA_DLL_EXPORT Void RegisterStaticComponent(const StaticComponentEntry &entry);
		BOCA_DLL_EXPORT const Array<StaticComponentEntry> &GetStaticComponentEntries();
	};
};

#define BOCA_STATIC_COMPONENT_INIT(componentName, componentTypeStr, populateBody)					\
extern "C"	\
{	\
	const char *BoCA_##componentName##_GetComponentSpecs();	\
	void *BoCA_##componentName##_Create();	\
	bool BoCA_##componentName##_Delete(void *);	\
	void *BoCA_##componentName##_GetConfigurationLayer(void *);	\
	bool BoCA_##componentName##_GetErrorState(const void *);	\
	const void *BoCA_##componentName##_GetErrorString(const void *);	\
	const void *BoCA_##componentName##_GetConfiguration(void *);	\
	bool BoCA_##componentName##_SetConfiguration(void *, const void *);	\
}	\
namespace BoCA														\
{															\
	namespace													\
	{														\
		static Void StaticInit_##componentName()								\
		{													\
			smooth::AttachDLL(NIL);										\
		}													\
		static Void StaticCleanup_##componentName()								\
		{													\
			smooth::DetachDLL();										\
		}													\
		static Void PopulateStaticSpecs_##componentName(BoCA::AS::ComponentSpecs *specs)			\
		{													\
			specs->id = #componentName;								\
			specs->func_GetComponentSpecs		= &BoCA_##componentName##_GetComponentSpecs;		\
			specs->func_Create			= &BoCA_##componentName##_Create;			\
			specs->func_Delete			= &BoCA_##componentName##_Delete;			\
			specs->func_GetConfigurationLayer	= &BoCA_##componentName##_GetConfigurationLayer;	\
			specs->func_GetErrorState		= &BoCA_##componentName##_GetErrorState;		\
			specs->func_GetErrorString		= &BoCA_##componentName##_GetErrorString;		\
			specs->func_GetConfiguration		= &BoCA_##componentName##_GetConfiguration;		\
			specs->func_SetConfiguration		= &BoCA_##componentName##_SetConfiguration;		\
			populateBody											\
		}													\
		struct StaticComponentRegistrar_##componentName								\
		{													\
			StaticComponentRegistrar_##componentName()							\
			{												\
				BoCA::AS::StaticComponentEntry entry =							\
				{											\
					#componentName,									\
					componentTypeStr,								\
					&PopulateStaticSpecs_##componentName,						\
					&StaticInit_##componentName,							\
					&StaticCleanup_##componentName							\
				};											\
				BoCA::AS::RegisterStaticComponent(entry);						\
			}												\
		};													\
		static StaticComponentRegistrar_##componentName g_staticRegistrar_##componentName;			\
	}														\
}

#define BOCA_STATIC_REGISTER_DECODER(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "decoder",									\
	specs->func_SetAudioTrackInfo	= &BoCA_##componentName##_SetAudioTrackInfo;					\
	specs->func_CanOpenStream	= &BoCA_##componentName##_CanOpenStream;					\
	specs->func_GetStreamInfo	= &BoCA_##componentName##_GetStreamInfo;					\
	specs->func_IsThreadSafe	= (bool (*)(void *)) &BoCA_##componentName##_IsThreadSafe;			\
	specs->func_GetInBytes		= &BoCA_##componentName##_GetInBytes;						\
	specs->func_Activate		= &BoCA_##componentName##_Activate;						\
	specs->func_Deactivate		= &BoCA_##componentName##_Deactivate;						\
	specs->func_Seek		= &BoCA_##componentName##_Seek;							\
	specs->func_ReadData		= &BoCA_##componentName##_ReadData;						\
	specs->func_SetDriver		= &BoCA_##componentName##_SetDriver;						\
)

#define BOCA_STATIC_REGISTER_ENCODER(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "encoder",									\
	specs->func_SetAudioTrackInfo	= &BoCA_##componentName##_SetAudioTrackInfo;					\
	specs->func_SetOutputFormat	= &BoCA_##componentName##_SetOutputFormat;					\
	specs->func_GetOutputFileExtension = &BoCA_##componentName##_GetOutputFileExtension;				\
	specs->func_GetNumberOfPasses	= &BoCA_##componentName##_GetNumberOfPasses;					\
	specs->func_IsThreadSafe	= (bool (*)(void *)) &BoCA_##componentName##_IsThreadSafe;			\
	specs->func_IsLossless		= (bool (*)(void *)) &BoCA_##componentName##_IsLossless;			\
	specs->func_Activate		= &BoCA_##componentName##_Activate;						\
	specs->func_Deactivate		= &BoCA_##componentName##_Deactivate;						\
	specs->func_WriteData		= &BoCA_##componentName##_WriteData;						\
	specs->func_NextPass		= &BoCA_##componentName##_NextPass;						\
	specs->func_SetDriver		= &BoCA_##componentName##_SetDriver;						\
)

#define BOCA_STATIC_REGISTER_DSP(componentName)										\
BOCA_STATIC_COMPONENT_INIT(componentName, "dsp",										\
	specs->func_SetAudioTrackInfo	= &BoCA_##componentName##_SetAudioTrackInfo;					\
	specs->func_GetFormatInfo	= &BoCA_##componentName##_GetFormatInfo;					\
	specs->func_IsThreadSafe	= (bool (*)(void *)) &BoCA_##componentName##_IsThreadSafe;			\
	specs->func_Activate		= &BoCA_##componentName##_Activate;						\
	specs->func_Deactivate		= &BoCA_##componentName##_Deactivate;						\
	specs->func_TransformData	= &BoCA_##componentName##_TransformData;					\
	specs->func_Flush		= &BoCA_##componentName##_Flush;						\
)

#define BOCA_STATIC_REGISTER_MUXER(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "muxer",									\
	specs->func_SetAudioTrackInfo	= &BoCA_##componentName##_SetAudioTrackInfo;					\
	specs->func_GetFormatInfo	= &BoCA_##componentName##_GetFormatInfo;					\
	specs->func_SetDriver		= &BoCA_##componentName##_SetDriver;						\
	specs->func_Open		= &BoCA_##componentName##_Open;							\
	specs->func_Close		= &BoCA_##componentName##_Close;						\
	specs->func_GetCodec		= &BoCA_##componentName##_GetCodec;						\
	specs->func_SetCodec		= &BoCA_##componentName##_SetCodec;						\
	specs->func_GetCodecConfig	= &BoCA_##componentName##_GetCodecConfig;					\
	specs->func_SetCodecConfig	= &BoCA_##componentName##_SetCodecConfig;					\
	specs->func_GetTimeScale	= &BoCA_##componentName##_GetTimeScale;						\
	specs->func_SetTimeScale	= &BoCA_##componentName##_SetTimeScale;						\
	specs->func_GetGaplessInfo	= &BoCA_##componentName##_GetGaplessInfo;					\
	specs->func_SetGaplessInfo	= &BoCA_##componentName##_SetGaplessInfo;					\
	specs->func_GetNumberOfPackets	= &BoCA_##componentName##_GetNumberOfPackets;					\
	specs->func_GetDuration	= &BoCA_##componentName##_GetDuration;						\
	specs->func_SeekPacket		= &BoCA_##componentName##_SeekPacket;						\
	specs->func_ReadPacket		= &BoCA_##componentName##_ReadPacket;						\
	specs->func_WritePacket		= &BoCA_##componentName##_WritePacket;						\
	specs->func_MuxerUpdateStreamInfo = &BoCA_##componentName##_UpdateStreamInfo;					\
	specs->func_OptimizeFile	= &BoCA_##componentName##_OptimizeFile;						\
)

#define BOCA_STATIC_REGISTER_OUTPUT(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "output",									\
	specs->func_SetAudioTrackInfo	= &BoCA_##componentName##_SetAudioTrackInfo;					\
	specs->func_IsThreadSafe	= (bool (*)(void *)) &BoCA_##componentName##_IsThreadSafe;			\
	specs->func_Activate		= &BoCA_##componentName##_Activate;						\
	specs->func_Deactivate		= &BoCA_##componentName##_Deactivate;						\
	specs->func_WriteData		= &BoCA_##componentName##_WriteData;						\
	specs->func_Finish		= &BoCA_##componentName##_Finish;						\
	specs->func_CanWrite		= &BoCA_##componentName##_CanWrite;						\
	specs->func_SetPause		= &BoCA_##componentName##_SetPause;						\
	specs->func_IsPlaying		= &BoCA_##componentName##_IsPlaying;						\
)

#define BOCA_STATIC_REGISTER_PLAYLIST(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "playlist",									\
	specs->func_SetTrackList	= &BoCA_##componentName##_SetTrackList;						\
	specs->func_CanOpenFile		= &BoCA_##componentName##_CanOpenFile;						\
	specs->func_ReadPlaylist	= &BoCA_##componentName##_ReadPlaylist;						\
	specs->func_WritePlaylist	= &BoCA_##componentName##_WritePlaylist;					\
)

#define BOCA_STATIC_REGISTER_TAGGER(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "tagger",									\
	specs->func_SetVendorString	= &BoCA_##componentName##_SetVendorString;					\
	specs->func_ParseBuffer		= &BoCA_##componentName##_ParseBuffer;						\
	specs->func_ParseStreamInfo	= &BoCA_##componentName##_ParseStreamInfo;					\
	specs->func_RenderBuffer	= &BoCA_##componentName##_RenderBuffer;						\
	specs->func_RenderStreamInfo	= &BoCA_##componentName##_RenderStreamInfo;					\
	specs->func_UpdateStreamInfo	= &BoCA_##componentName##_UpdateStreamInfo;					\
)

#define BOCA_STATIC_REGISTER_VERIFIER(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "verifier",									\
	specs->func_SetAudioTrackInfo	= &BoCA_##componentName##_SetAudioTrackInfo;					\
	specs->func_CanVerifyTrack	= &BoCA_##componentName##_CanVerifyTrack;					\
	specs->func_IsThreadSafe	= (bool (*)(void *)) &BoCA_##componentName##_IsThreadSafe;			\
	specs->func_Activate		= &BoCA_##componentName##_Activate;						\
	specs->func_Deactivate		= &BoCA_##componentName##_Deactivate;						\
	specs->func_ProcessData		= &BoCA_##componentName##_ProcessData;						\
	specs->func_Verify		= &BoCA_##componentName##_Verify;						\
)

#define BOCA_STATIC_REGISTER_DEVICEINFO(componentName)									\
BOCA_STATIC_COMPONENT_INIT(componentName, "deviceinfo",									\
	specs->func_GetNumberOfDevices	= &BoCA_##componentName##_GetNumberOfDevices;					\
	specs->func_GetNthDeviceInfo	= &BoCA_##componentName##_GetNthDeviceInfo;					\
	specs->func_IsNthDeviceTrayOpen = &BoCA_##componentName##_IsNthDeviceTrayOpen;					\
	specs->func_OpenNthDeviceTray	= &BoCA_##componentName##_OpenNthDeviceTray;					\
	specs->func_CloseNthDeviceTray	= &BoCA_##componentName##_CloseNthDeviceTray;					\
	specs->func_GetNthDeviceTrackList = &BoCA_##componentName##_GetNthDeviceTrackList;				\
	specs->func_GetNthDeviceMCDI	= &BoCA_##componentName##_GetNthDeviceMCDI;					\
)

#endif
