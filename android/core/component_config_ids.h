 /* fre:ac - free audio converter
  * Copyright (C) 2001-2026 Robert Kausch <robert.kausch@freac.org>
  *
  * This program is free software; you can redistribute it and/or
  * modify it under the terms of the GNU General Public License as
  * published by the Free Software Foundation, either version 2 of
  * the License, or (at your option) any later version.
  *
  * THIS PACKAGE IS PROVIDED "AS IS" AND WITHOUT ANY EXPRESS OR
  * IMPLIED WARRANTIES, INCLUDING, WITHOUT LIMITATION, THE IMPLIED
  * WARRANTIES OF MERCHANTIBILITY AND FITNESS FOR A PARTICULAR PURPOSE. */

#ifndef H_ANDROID_HEADLESS_CONFIG_CONSTANTS
#define H_ANDROID_HEADLESS_CONFIG_CONSTANTS

#include <smooth.h>
#include <boca.h>
#include "boca/common/configlayer.h"

/* Headless component translation units are compiled outside namespace BoCA and rely on
 * unqualified ConfigLayer / Engine / component type names in out-of-line member definitions.
 */
using namespace BoCA;

/* Provides ConfigID / Config* constants for BoCA components and returns NIL from
 * GetConfigurationLayer() in headless Android builds so desktop GUI widgets
 * (GroupBox, CheckBox, Slider, ComboBox, etc.) do not need to be compiled into
 * base codec modules.
 */

namespace BoCA
{
	struct ConfigureCueSheet	{ static const String ConfigID; };
	struct ConfigureMAD		{ static const String ConfigID; };
	struct ConfigureMPG123		{ static const String ConfigID; };
	struct ConfigureOpus		{ static const String ConfigID; };
	struct ConfigureCDIO		{ static const String ConfigID; };
	struct ConfigureCDParanoia	{ static const String ConfigID; };

	struct ConfigureChannels	{ static const String ConfigID; };
	struct ConfigureFormat		{ static const String ConfigID; };
	struct ConfigureResample	{ static const String ConfigID; };
	struct ConfigureRNNoise		{ static const String ConfigID; };
	struct ConfigureRubberBand	{ static const String ConfigID; };
	struct ConfigureSurround	{ static const String ConfigID; };
	struct ConfigureVolume		{ static const String ConfigID; };

	struct ConfigureBonk		{ static const String ConfigID; };
	struct ConfigureFAAC		{ static const String ConfigID; };
	struct ConfigureFDKAAC		{ static const String ConfigID; };
	struct ConfigureFLAC		{ static const String ConfigID; };
	struct ConfigureLAME		{ static const String ConfigID; };
	struct ConfigureMAC		{ static const String ConfigID; };
	struct ConfigureMultiEncoderHub	{ static const String ConfigID; };
	struct ConfigureSndFile		{ static const String ConfigID; };
	struct ConfigureSpeex		{ static const String ConfigID; };
	struct ConfigureVOAAC		{ static const String ConfigID; };
	struct ConfigureVorbis		{ static const String ConfigID; };

	struct ConfigureMP4		{ static const String ConfigID; };

	struct ConfigureAccurateRip
	{
		static const String ConfigID;
		static const String ConfigCategoryRipperID;
		static const String ConfigEnabledID;
		static const Bool   ConfigEnabledDefault;
		static const String ConfigPathID;
		static const String ConfigPathDefault;
		static const String ConfigEnableCacheID;
		static const Bool   ConfigEnableCacheDefault;
		static const String ConfigExpireCacheID;
		static const Int    ConfigExpireCacheDefault;
		static const String ConfigNotifyMissingEntryID;
		static const Bool   ConfigNotifyMissingEntryDefault;
		static const String ConfigNotifySuccessID;
		static const Bool   ConfigNotifySuccessDefault;
		static const String ResourcesFolder;
	};
};

#endif
