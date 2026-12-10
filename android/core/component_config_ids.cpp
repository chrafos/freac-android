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

#include "component_config_ids.h"

namespace BoCA
{
	const String ConfigureCueSheet::ConfigID		= "CueSheet";
	const String ConfigureMAD::ConfigID			= "MAD";
	const String ConfigureMPG123::ConfigID			= "mpg123";
	const String ConfigureOpus::ConfigID			= "OpusDecoder";
	const String ConfigureCDIO::ConfigID			= "Ripper";
	const String ConfigureCDParanoia::ConfigID		= "Ripper";

	const String ConfigureChannels::ConfigID		= "Channels";
	const String ConfigureFormat::ConfigID			= "Format";
	const String ConfigureResample::ConfigID		= "Resample";
	const String ConfigureRNNoise::ConfigID			= "rnnoise";
	const String ConfigureRubberBand::ConfigID		= "RubberBand";
	const String ConfigureSurround::ConfigID		= "Surround";
	const String ConfigureVolume::ConfigID			= "Volume";

	const String ConfigureBonk::ConfigID			= "Bonk";
	const String ConfigureFAAC::ConfigID			= "FAAC";
	const String ConfigureFDKAAC::ConfigID			= "FDKAAC";
	const String ConfigureFLAC::ConfigID			= "FLAC";
	const String ConfigureLAME::ConfigID			= "LAME";
	const String ConfigureMAC::ConfigID			= "MAC";
	const String ConfigureMultiEncoderHub::ConfigID		= "meh!";
	const String ConfigureOpusEnc::ConfigID			= "Opus";
	const String ConfigureSndFile::ConfigID			= "SndFile";
	const String ConfigureSpeex::ConfigID			= "Speex";
	const String ConfigureVOAAC::ConfigID			= "VOAACEnc";
	const String ConfigureVorbis::ConfigID			= "Vorbis";

	const String ConfigureMP4::ConfigID			= "MP4";

	const String ConfigureAccurateRip::ConfigID			= "AccurateRip";
	const String ConfigureAccurateRip::ConfigCategoryRipperID	= "Ripper";
	const String ConfigureAccurateRip::ConfigEnabledID		= "Enabled";
	const Bool   ConfigureAccurateRip::ConfigEnabledDefault		= True;
	const String ConfigureAccurateRip::ConfigPathID			= "Path";
	const String ConfigureAccurateRip::ConfigPathDefault		= "http://accuraterip.com/accuraterip/";
	const String ConfigureAccurateRip::ConfigEnableCacheID		= "EnableCache";
	const Bool   ConfigureAccurateRip::ConfigEnableCacheDefault	= True;
	const String ConfigureAccurateRip::ConfigExpireCacheID		= "ExpireCache";
	const Int    ConfigureAccurateRip::ConfigExpireCacheDefault	= 30;
	const String ConfigureAccurateRip::ConfigNotifyMissingEntryID	= "NotifyMissingEntry";
	const Bool   ConfigureAccurateRip::ConfigNotifyMissingEntryDefault = False;
	const String ConfigureAccurateRip::ConfigNotifySuccessID	= "NotifySuccess";
	const Bool   ConfigureAccurateRip::ConfigNotifySuccessDefault	= False;
	const String ConfigureAccurateRip::ResourcesFolder		= "freac.verifier.accuraterip";
};
