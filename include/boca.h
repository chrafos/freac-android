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

#ifndef H_BOCA_BOCA
#define H_BOCA_BOCA

#include <smooth.h>

using namespace smooth;

#if defined BOCA_COMPONENT_BUILD || defined BOCA_STATIC_COMPONENT_BUILD
# ifdef __WIN32__
#  define BOCA_EXPORT __declspec (dllexport)
# else
#  define BOCA_EXPORT __attribute__ ((visibility ("default")))
# endif

# include "boca/component/component.h"
# include "boca/component/decodercomponent.h"
# include "boca/component/encodercomponent.h"
# include "boca/component/deviceinfocomponent.h"
# include "boca/component/dspcomponent.h"
# include "boca/component/extensioncomponent.h"
# include "boca/component/muxercomponent.h"
# include "boca/component/outputcomponent.h"
# include "boca/component/playlistcomponent.h"
# include "boca/component/taggercomponent.h"
# include "boca/component/verifiercomponent.h"
#else
# ifdef __WIN32__
#  define BOCA_EXPORT __declspec (dllimport)
# else
#  define BOCA_EXPORT __attribute__ ((visibility ("default")))
# endif

# include "boca/core/core.h"
#endif

#include "boca/application/component.h"
#include "boca/application/componentspecs.h"
#include "boca/application/decodercomponent.h"
#include "boca/application/encodercomponent.h"
#include "boca/application/deviceinfocomponent.h"
#include "boca/application/dspcomponent.h"
#include "boca/application/extensioncomponent.h"
#include "boca/application/muxercomponent.h"
#include "boca/application/outputcomponent.h"
#include "boca/application/playlistcomponent.h"
#include "boca/application/taggercomponent.h"
#include "boca/application/verifiercomponent.h"
#include "boca/application/registry.h"

#include "boca/common/config.h"
#include "boca/common/configlayer.h"
#include "boca/common/formatconverter.h"
#include "boca/common/i18n.h"
#include "boca/common/muxer.h"
#include "boca/common/protocol.h"
#include "boca/common/utilities.h"

#include "boca/common/metadata/device.h"
#include "boca/common/metadata/mcdi.h"
#include "boca/common/metadata/track.h"

#include "boca/common/communication/application.h"
#include "boca/common/communication/engine.h"
#include "boca/common/communication/joblist.h"
#include "boca/common/communication/menu.h"
#include "boca/common/communication/settings.h"

#if defined __WIN32__
#	define BOCA_STATIC_COMPONENT_EXPORT
#else
#	define BOCA_STATIC_COMPONENT_EXPORT
#endif

#if defined BOCA_STATIC_COMPONENT_BUILD
#	include <smooth/dll.h>
#	include "boca/application/staticregistry.h"
#	define BoCA_BEGIN_COMPONENT(componentName)																												\
	namespace BoCA { struct StaticComponentRegistrar_##componentName; }

#	define BoCA_SYMBOL_EXPORT
#	define BOCA_STATIC_HOOK_DECODER(componentName)		BOCA_STATIC_REGISTER_DECODER(componentName)
#	define BOCA_STATIC_HOOK_ENCODER(componentName)		BOCA_STATIC_REGISTER_ENCODER(componentName)
#	define BOCA_STATIC_HOOK_DEVICEINFO(componentName)	BOCA_STATIC_REGISTER_DEVICEINFO(componentName)
#	define BOCA_STATIC_HOOK_DSP(componentName)		BOCA_STATIC_REGISTER_DSP(componentName)
#	define BOCA_STATIC_HOOK_MUXER(componentName)		BOCA_STATIC_REGISTER_MUXER(componentName)
#	define BOCA_STATIC_HOOK_OUTPUT(componentName)		BOCA_STATIC_REGISTER_OUTPUT(componentName)
#	define BOCA_STATIC_HOOK_PLAYLIST(componentName)		BOCA_STATIC_REGISTER_PLAYLIST(componentName)
#	define BOCA_STATIC_HOOK_TAGGER(componentName)		BOCA_STATIC_REGISTER_TAGGER(componentName)
#	define BOCA_STATIC_HOOK_VERIFIER(componentName)		BOCA_STATIC_REGISTER_VERIFIER(componentName)
#else
#	define BoCA_SYMBOL_EXPORT BOCA_EXPORT
#	define BOCA_STATIC_HOOK_DECODER(componentName)
#	define BOCA_STATIC_HOOK_ENCODER(componentName)
#	define BOCA_STATIC_HOOK_DEVICEINFO(componentName)
#	define BOCA_STATIC_HOOK_DSP(componentName)
#	define BOCA_STATIC_HOOK_MUXER(componentName)
#	define BOCA_STATIC_HOOK_OUTPUT(componentName)
#	define BOCA_STATIC_HOOK_PLAYLIST(componentName)
#	define BOCA_STATIC_HOOK_TAGGER(componentName)
#	define BOCA_STATIC_HOOK_VERIFIER(componentName)
#	define BoCA_BEGIN_COMPONENT(componentName)																												\
	extern "C" {																																\
		BOCA_EXPORT const char *BoCA_GetComponentName()										{ return (const char *) #componentName; }												\
	}
#endif

#define BoCA_DEFINE_DECODER_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetAudioTrackInfo(void *component, const void *track)			{ return ((BoCA::componentName *) component)->SetAudioTrackInfo(*((const BoCA::Track *) track)); }					\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_CanOpenStream(void *component, const wchar_t *file)			{ return ((BoCA::componentName *) component)->CanOpenStream(file); }									\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_GetStreamInfo(void *component, const wchar_t *file, void *track)		{ return ((BoCA::componentName *) component)->GetStreamInfo(file, *((BoCA::Track *) track)); }						\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsThreadSafe(const void *component)					{ return ((const BoCA::componentName *) component)->IsThreadSafe(); }									\
																																		\
		BoCA_SYMBOL_EXPORT __int64 BoCA_##componentName##_GetInBytes(const void *component)					{ return ((const BoCA::componentName *) component)->GetInBytes(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Activate(void *component)						{ return ((BoCA::componentName *) component)->Activate(); }										\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Deactivate(void *component)						{ return ((BoCA::componentName *) component)->Deactivate(); }										\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Seek(void *component, __int64 samplePosition)				{ return ((BoCA::componentName *) component)->Seek(samplePosition); }									\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_ReadData(void *component, void *buffer)					{ return ((BoCA::componentName *) component)->ReadData(*((Buffer<UnsignedByte> *) buffer)); }						\
																																		\
		BoCA_SYMBOL_EXPORT void BoCA_##componentName##_SetDriver(void *component, void *driver)					{ return ((BoCA::componentName *) component)->SetDriver((IO::Driver *) driver); }							\
	}																																		\
	BOCA_STATIC_HOOK_DECODER(componentName)

#define BoCA_DEFINE_ENCODER_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetAudioTrackInfo(void *component, const void *track)			{ return ((BoCA::componentName *) component)->SetAudioTrackInfo(*((const BoCA::Track *) track)); }					\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetOutputFormat(void *component, int n)					{ return ((BoCA::componentName *) component)->SetOutputFormat(n); }									\
		BoCA_SYMBOL_EXPORT char *BoCA_##componentName##_GetOutputFileExtension(void *component)				{ return ((BoCA::componentName *) component)->GetOutputFileExtension(); }								\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_GetNumberOfPasses(void *component)					{ return ((BoCA::componentName *) component)->GetNumberOfPasses(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsThreadSafe(const void *component)					{ return ((const BoCA::componentName *) component)->IsThreadSafe(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsLossless(const void *component)					{ return ((const BoCA::componentName *) component)->IsLossless(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Activate(void *component)						{ return ((BoCA::componentName *) component)->Activate(); }										\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Deactivate(void *component)						{ return ((BoCA::componentName *) component)->Deactivate(); }										\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_WriteData(void *component, void *buffer)					{ return ((BoCA::componentName *) component)->WriteData(*((Buffer<UnsignedByte> *) buffer)); }						\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_NextPass(void *component)						{ return ((BoCA::componentName *) component)->NextPass(); }										\
																																		\
		BoCA_SYMBOL_EXPORT void BoCA_##componentName##_SetDriver(void *component, void *driver)					{ return ((BoCA::componentName *) component)->SetDriver((IO::Driver *) driver); }							\
	}																																		\
	BOCA_STATIC_HOOK_ENCODER(componentName)

#define BoCA_DEFINE_DEVICEINFO_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_GetNumberOfDevices(void *component)					{ return ((BoCA::componentName *) component)->GetNumberOfDevices(); }									\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_GetNthDeviceInfo(void *component, int n)				{ return &((BoCA::componentName *) component)->GetNthDeviceInfo(n); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsNthDeviceTrayOpen(void *component, int n)				{ return ((BoCA::componentName *) component)->IsNthDeviceTrayOpen(n); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_OpenNthDeviceTray(void *component, int n)				{ return ((BoCA::componentName *) component)->OpenNthDeviceTray(n); }									\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_CloseNthDeviceTray(void *component, int n)				{ return ((BoCA::componentName *) component)->CloseNthDeviceTray(n); }									\
																																		\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_GetNthDeviceTrackList(void *component, int n)			{ return &((BoCA::componentName *) component)->GetNthDeviceTrackList(n); }								\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_GetNthDeviceMCDI(void *component, int n)				{ return &((BoCA::componentName *) component)->GetNthDeviceMCDI(n); }									\
	}																																		\
	BOCA_STATIC_HOOK_DEVICEINFO(componentName)

#define BoCA_DEFINE_DSP_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetAudioTrackInfo(void *component, const void *track)			{ return ((BoCA::componentName *) component)->SetAudioTrackInfo(*((const BoCA::Track *) track)); }					\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_GetFormatInfo(void *component)					{ return &((BoCA::componentName *) component)->GetFormatInfo(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsThreadSafe(const void *component)					{ return ((const BoCA::componentName *) component)->IsThreadSafe(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Activate(void *component)						{ return ((BoCA::componentName *) component)->Activate(); }										\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Deactivate(void *component)						{ return ((BoCA::componentName *) component)->Deactivate(); }										\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_TransformData(void *component, void *buffer)				{ return ((BoCA::componentName *) component)->TransformData(*((Buffer<UnsignedByte> *) buffer)); }					\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_Flush(void *component, void *buffer)					{ return ((BoCA::componentName *) component)->Flush(*((Buffer<UnsignedByte> *) buffer)); }						\
	}																																		\
	BOCA_STATIC_HOOK_DSP(componentName)

#define BoCA_DEFINE_EXTENSION_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT void *BoCA_##componentName##_GetMainTabLayer(void *component)					{ return ((BoCA::componentName *) component)->getMainTabLayer.Emit(); }									\
		BoCA_SYMBOL_EXPORT void *BoCA_##componentName##_GetStatusBarLayer(void *component)					{ return ((BoCA::componentName *) component)->getStatusBarLayer.Emit(); }								\
	}

#define BoCA_DEFINE_MUXER_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetAudioTrackInfo(void *component, const void *track)			{ return ((BoCA::componentName *) component)->SetAudioTrackInfo(*((const BoCA::Track *) track)); }					\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_GetFormatInfo(void *component)					{ return &((BoCA::componentName *) component)->GetFormatInfo(); }									\
																																		\
		BoCA_SYMBOL_EXPORT void BoCA_##componentName##_SetDriver(void *component, void *driver)					{ return ((BoCA::componentName *) component)->SetDriver((IO::Driver *) driver); }							\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Open(void *component, int mode)						{ return ((BoCA::componentName *) component)->Open((BoCA::MuxerMode) mode); }								\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Close(void *component)							{ return ((BoCA::componentName *) component)->Close(); }										\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_GetCodec(const void *component)						{ return ((const BoCA::componentName *) component)->GetCodec(); }									\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetCodec(void *component, int codec)					{ return ((BoCA::componentName *) component)->SetCodec((BoCA::MuxerCodec) codec); }							\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_GetCodecConfig(const void *component, void *buffer)			{ return ((const BoCA::componentName *) component)->GetCodecConfig(*((Buffer<UnsignedByte> *) buffer)); }				\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetCodecConfig(void *component, const void *buffer)			{ return ((BoCA::componentName *) component)->SetCodecConfig(*((const Buffer<UnsignedByte> *) buffer)); }				\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_GetTimeScale(const void *component)					{ return ((const BoCA::componentName *) component)->GetTimeScale(); }									\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetTimeScale(void *component, int timeScale)				{ return ((BoCA::componentName *) component)->SetTimeScale(timeScale); }								\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_GetGaplessInfo(const void *component, int *d, int *p, __int64 *l)	{ return ((const BoCA::componentName *) component)->GetGaplessInfo(*((Int *) d), *((Int *) p), *((Int64 *) l)); }			\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetGaplessInfo(void *component, int d, int p, __int64 l)			{ return ((BoCA::componentName *) component)->SetGaplessInfo(d, p, l); }								\
																																		\
		BoCA_SYMBOL_EXPORT __int64 BoCA_##componentName##_GetNumberOfPackets(void *component)					{ return ((BoCA::componentName *) component)->GetNumberOfPackets(); }									\
		BoCA_SYMBOL_EXPORT __int64 BoCA_##componentName##_GetDuration(void *component)						{ return ((BoCA::componentName *) component)->GetDuration(); }										\
																																		\
		BoCA_SYMBOL_EXPORT __int64 BoCA_##componentName##_SeekPacket(void *component, __int64 position)				{ return ((BoCA::componentName *) component)->SeekPacket(position); }									\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_ReadPacket(void *component, void *buffer, __int64 *position, int *flags)	{ return ((BoCA::componentName *) component)->ReadPacket(*((Buffer<UnsignedByte> *) buffer), *((Int64 *) position), *((Int *) flags)); } \
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_WritePacket(void *component, const unsigned char *d, int s, __int64 p, int f) { return ((BoCA::componentName *) component)->WritePacket(d, s, p, f); }								\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_UpdateStreamInfo(void *component)					{ return ((BoCA::componentName *) component)->UpdateStreamInfo(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_OptimizeFile(void *component, const wchar_t *file)			{ return ((BoCA::componentName *) component)->OptimizeFile(file); }									\
	}																																		\
	BOCA_STATIC_HOOK_MUXER(componentName)

#define BoCA_DEFINE_OUTPUT_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetAudioTrackInfo(void *component, const void *track)			{ return ((BoCA::componentName *) component)->SetAudioTrackInfo(*((const BoCA::Track *) track)); }					\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsThreadSafe(const void *component)					{ return ((const BoCA::componentName *) component)->IsThreadSafe(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Activate(void *component)						{ return ((BoCA::componentName *) component)->Activate(); }										\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Deactivate(void *component)						{ return ((BoCA::componentName *) component)->Deactivate(); }										\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_WriteData(void *component, void *buffer)					{ return ((BoCA::componentName *) component)->WriteData(*((Buffer<UnsignedByte> *) buffer)); }						\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Finish(void *component)							{ return ((BoCA::componentName *) component)->Finish(); }										\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_CanWrite(void *component)						{ return ((BoCA::componentName *) component)->CanWrite(); }										\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_SetPause(void *component, bool pause)					{ return ((BoCA::componentName *) component)->SetPause(pause); }									\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsPlaying(void *component)						{ return ((BoCA::componentName *) component)->IsPlaying(); }										\
	}																																		\
	BOCA_STATIC_HOOK_OUTPUT(componentName)

#define BoCA_DEFINE_PLAYLIST_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT void BoCA_##componentName##_SetTrackList(void *component, const void *trackList)			{ return ((BoCA::componentName *) component)->SetTrackList(*((const Array<BoCA::Track> *) trackList)); }				\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_CanOpenFile(void *component, const wchar_t *file)			{ return ((BoCA::componentName *) component)->CanOpenFile(file); }									\
																																		\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_ReadPlaylist(void *component, const wchar_t *file)		{ return &((BoCA::componentName *) component)->ReadPlaylist(file); }									\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_WritePlaylist(void *component, const wchar_t *file)			{ return ((BoCA::componentName *) component)->WritePlaylist(file); }									\
	}																																		\
	BOCA_STATIC_HOOK_PLAYLIST(componentName)

#define BoCA_DEFINE_TAGGER_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT void BoCA_##componentName##_SetVendorString(void *component, const wchar_t *vendor)			{ return ((BoCA::componentName *) component)->SetVendorString(vendor); }								\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_ParseBuffer(void *component, const void *buffer, void *track)		{ return ((BoCA::componentName *) component)->ParseBuffer(*((const Buffer<UnsignedByte> *) buffer), *((BoCA::Track *) track)); }	\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_ParseStreamInfo(void *component, const wchar_t *file, void *track)	{ return ((BoCA::componentName *) component)->ParseStreamInfo(file, *((BoCA::Track *) track)); }					\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_RenderBuffer(void *component, void *buffer, const void *track)		{ return ((BoCA::componentName *) component)->RenderBuffer(*((Buffer<UnsignedByte> *) buffer), *((const BoCA::Track *) track)); }	\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_RenderStreamInfo(void *component, const wchar_t *file, const void *track) { return ((BoCA::componentName *) component)->RenderStreamInfo(file, *((const BoCA::Track *) track)); }					\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_UpdateStreamInfo(void *component, const wchar_t *file, const void *track) { return ((BoCA::componentName *) component)->UpdateStreamInfo(file, *((const BoCA::Track *) track)); }					\
	}																																		\
	BOCA_STATIC_HOOK_TAGGER(componentName)

#define BoCA_DEFINE_VERIFIER_COMPONENT(componentName)																												\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetAudioTrackInfo(void *component, const void *track)			{ return ((BoCA::componentName *) component)->SetAudioTrackInfo(*((BoCA::Track *) track)); }						\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_CanVerifyTrack(void *component, const void *track)			{ return ((BoCA::componentName *) component)->CanVerifyTrack(*((BoCA::Track *) track)); }						\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_IsThreadSafe(const void *component)					{ return ((const BoCA::componentName *) component)->IsThreadSafe(); }									\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Activate(void *component)						{ return ((BoCA::componentName *) component)->Activate(); }										\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Deactivate(void *component)						{ return ((BoCA::componentName *) component)->Deactivate(); }										\
																																		\
		BoCA_SYMBOL_EXPORT int BoCA_##componentName##_ProcessData(void *component, void *buffer)				{ return ((BoCA::componentName *) component)->ProcessData(*((Buffer<UnsignedByte> *) buffer)); }					\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Verify(void *component)							{ return ((BoCA::componentName *) component)->Verify(); }										\
	}																																		\
	BOCA_STATIC_HOOK_VERIFIER(componentName)

#define BoCA_END_COMPONENT(componentName)																													\
	extern "C" {																																\
		BoCA_SYMBOL_EXPORT const char *BoCA_##componentName##_GetComponentSpecs()						{ return BoCA::componentName::GetComponentSpecs().ConvertTo("UTF-8"); }									\
																																		\
		BoCA_SYMBOL_EXPORT void *BoCA_##componentName##_Create()								{ return new BoCA::componentName(); }													\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_Delete(void *component)							{ delete ((BoCA::componentName *) component); return True; }										\
																																		\
		BoCA_SYMBOL_EXPORT void *BoCA_##componentName##_GetConfigurationLayer(void *component)					{ return ((BoCA::componentName *) component)->GetConfigurationLayer(); }								\
																																		\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_GetErrorState(const void *component)					{ return ((const BoCA::componentName *) component)->GetErrorState(); }									\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_GetErrorString(const void *component)				{ return &((const BoCA::componentName *) component)->GetErrorString(); }								\
																																		\
		BoCA_SYMBOL_EXPORT const void *BoCA_##componentName##_GetConfiguration(void *component)				{ return ((BoCA::componentName *) component)->GetConfiguration(); }									\
		BoCA_SYMBOL_EXPORT bool BoCA_##componentName##_SetConfiguration(void *component, const void *configuration)		{ return ((BoCA::componentName *) component)->SetConfiguration((const BoCA::Config *) configuration); }					\
	}

#endif
