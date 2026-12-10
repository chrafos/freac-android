#include "splitter_engine.h"

#include <config.h>
#include <utilities.h>
#include <jobs/engine/convert.h>

using namespace smooth::IO;
using namespace BoCA;

freac::SplitterConfig::SplitterConfig()
{
	splitMode	= SplitterModeTime;
	splitAtTracks	= True;

	partDuration	= 15;
	durationUnit	= SplitterUnitMinutes;
	durationMode	= SplitterDurationApproximate;

	numberOfParts	= 2;

	repeatEnd	= False;
	repeatSeconds	= 5;

	metadataPattern	= "<albumartist> - <album>";
	filenamePattern	= "<albumartist> - <album> - <track>";
}

freac::SplitterConfig freac::SplitterConfig::LoadFromConfig(const BoCA::Config *config)
{
	SplitterConfig	 cfg;

	cfg.splitMode	    = config->GetIntValue(Config::CategorySplitterID, Config::SplitterSplitModeID, Config::SplitterSplitModeDefault);
	cfg.splitAtTracks   = config->GetIntValue(Config::CategorySplitterID, Config::SplitterSplitAtTracksID, Config::SplitterSplitAtTracksDefault);

	cfg.partDuration    = config->GetIntValue(Config::CategorySplitterID, Config::SplitterPartDurationID, Config::SplitterPartDurationDefault);
	cfg.durationUnit    = config->GetIntValue(Config::CategorySplitterID, Config::SplitterPartDurationUnitID, Config::SplitterPartDurationUnitDefault);
	cfg.durationMode    = config->GetIntValue(Config::CategorySplitterID, Config::SplitterPartDurationModeID, Config::SplitterPartDurationModeDefault);

	cfg.numberOfParts   = config->GetIntValue(Config::CategorySplitterID, Config::SplitterNumberOfPartsID, Config::SplitterNumberOfPartsDefault);

	cfg.repeatEnd	    = config->GetIntValue(Config::CategorySplitterID, Config::SplitterRepeatEndID, Config::SplitterRepeatEndDefault);
	cfg.repeatSeconds   = config->GetIntValue(Config::CategorySplitterID, Config::SplitterRepeatSecondsID, Config::SplitterRepeatSecondsDefault);

	cfg.metadataPattern = config->GetStringValue(Config::CategorySplitterID, Config::SplitterMetadataStringID, Config::SplitterMetadataStringDefault);
	cfg.filenamePattern = config->GetStringValue(Config::CategorySplitterID, Config::SplitterFileNamePatternID, Config::SplitterFileNamePatternDefault);

	return cfg;
}

Void freac::SplitterConfig::SaveToConfig(BoCA::Config *config) const
{
	config->SetIntValue(Config::CategorySplitterID, Config::SplitterSplitModeID, splitMode);
	config->SetIntValue(Config::CategorySplitterID, Config::SplitterSplitAtTracksID, splitAtTracks);

	config->SetIntValue(Config::CategorySplitterID, Config::SplitterPartDurationID, partDuration);
	config->SetIntValue(Config::CategorySplitterID, Config::SplitterPartDurationUnitID, durationUnit);
	config->SetIntValue(Config::CategorySplitterID, Config::SplitterPartDurationModeID, durationMode);

	config->SetIntValue(Config::CategorySplitterID, Config::SplitterNumberOfPartsID, numberOfParts);

	config->SetIntValue(Config::CategorySplitterID, Config::SplitterRepeatEndID, repeatEnd);
	config->SetIntValue(Config::CategorySplitterID, Config::SplitterRepeatSecondsID, repeatSeconds);

	config->SetStringValue(Config::CategorySplitterID, Config::SplitterMetadataStringID, metadataPattern);
	config->SetStringValue(Config::CategorySplitterID, Config::SplitterFileNamePatternID, filenamePattern);
}

Int64 freac::SplitterEngine::GetTrackDuration(const Track &track, Int durationRate)
{
	if	(track.length	    > 0) return Int64(durationRate) * track.length	 / track.GetFormat().rate;
	else if (track.approxLength > 0) return Int64(durationRate) * track.approxLength / track.GetFormat().rate;

	return Int64(durationRate) * 240;
}

Void freac::SplitterEngine::AddPreviousPartRepeat(const Array<Array<Track> > &resultTrackLists, Array<Track> &currentTrackList, Int64 &currentDuration, Int durationRate, Int repeatSeconds)
{
	Int64	 durationLeft = Int64(repeatSeconds) * durationRate;

	foreachreverse (const Array<Track> &trackList, resultTrackLists)
	{
		foreachreverse (const Track &track, trackList)
		{
			Track	 trackToAdd    = track;
			Int64	 trackDuration = GetTrackDuration(track, durationRate);
			Int64	 durationToAdd = Math::Min(trackDuration, durationLeft);
			Int64	 segmentLength = durationToAdd * trackToAdd.GetFormat().rate / durationRate;

			if	(trackToAdd.length	 > 0) { trackToAdd.sampleOffset = trackToAdd.length	  - segmentLength; trackToAdd.length	   = segmentLength; }
			else if (trackToAdd.approxLength > 0) { trackToAdd.sampleOffset = trackToAdd.approxLength - segmentLength; trackToAdd.approxLength = segmentLength; }

			currentTrackList.Add(trackToAdd);

			durationLeft -= durationToAdd;

			if (durationLeft == 0) break;
		}

		if (durationLeft == 0) break;
	}

	currentDuration = Int64(repeatSeconds) * durationRate - durationLeft;
}

const Track &freac::SplitterEngine::GetIdentifyingTrack(const Array<Track> &trackList, Bool repeatEnd, Int repeatSeconds)
{
	if (!repeatEnd) return trackList.GetFirst();

	Int	 durationRate = trackList.GetFirst().GetFormat().rate;
	Int64	 durationLeft = Int64(repeatSeconds) * durationRate;

	foreach (const Track &track, trackList)
	{
		Int64	 trackDuration = GetTrackDuration(track, durationRate);

		if (trackDuration > durationLeft) return track;

		durationLeft -= trackDuration;
	}

	return trackList.GetFirst();
}

Array<freac::SplitterPartPreview> freac::SplitterEngine::ComputeSplitParts(const Array<Track> &inputTracks, const SplitterConfig &cfg)
{
	Array<SplitterPartPreview>	 previews;

	if (inputTracks.Length() == 0) return previews;

	BoCA::Config	*config    = BoCA::Config::Get();
	String		 encoderID = config->GetStringValue(Config::CategorySettingsID, Config::SettingsEncoderID, Config::SettingsEncoderDefault);

	Int64	 targetDuration	= -1;
	Int	 durationMode	= cfg.durationMode;
	Int	 durationRate	= inputTracks.GetFirst().GetFormat().rate;

	if (durationRate <= 0) durationRate = 48000;

	if (cfg.splitMode == SplitterModeTime)
	{
		Int	 clampedDuration = Math::Max(1, Math::Min(cfg.partDuration, 999));

		if	(cfg.durationUnit == SplitterUnitSeconds) targetDuration = Int64(durationRate) * clampedDuration;
		else if (cfg.durationUnit == SplitterUnitMinutes) targetDuration = Int64(durationRate) * clampedDuration * 60;
		else						  targetDuration = Int64(durationRate) * clampedDuration * 3600;
	}
	else if (cfg.splitMode == SplitterModeParts)
	{
		Int	 clampedParts  = Math::Max(2, Math::Min(cfg.numberOfParts, 100));
		Float	 totalDuration = 0;

		foreach (const Track &track, inputTracks) totalDuration += GetTrackDuration(track, durationRate);

		if (cfg.repeatEnd) totalDuration += Float(cfg.repeatSeconds) * durationRate * (clampedParts - 1);

		targetDuration = Math::Ceil(totalDuration / clampedParts);
	}

	Array<Array<Track> >	 resultTrackLists;
	Array<Track>		 currentTrackList;
	Int64			 currentDuration = 0;
	String			 currentMetadataString;

	for (Int i = 0; i < inputTracks.Length(); i++)
	{
		const Track	&track = inputTracks.GetNth(i);

		if (cfg.splitMode == SplitterModeTime || cfg.splitMode == SplitterModeParts)
		{
			Int64	 trackDuration = GetTrackDuration(track, durationRate);

			if (currentTrackList.Length() > 0 && cfg.splitAtTracks)
			{
				Int64	 newDuration = currentDuration + trackDuration;

				if ((durationMode == 0 &&  newDuration			 >  targetDuration		     ) ||
				    (durationMode == 1 && (newDuration - targetDuration) > (targetDuration - currentDuration)))
				{
					resultTrackLists.Add(currentTrackList);
					currentTrackList.RemoveAll();

					currentDuration = 0;

					if (cfg.repeatEnd && i < inputTracks.Length() - 1) AddPreviousPartRepeat(resultTrackLists, currentTrackList, currentDuration, durationRate, cfg.repeatSeconds);
				}
			}

			if (cfg.splitAtTracks)
			{
				currentTrackList.Add(track);
				currentDuration += trackDuration;

				if (currentDuration >= targetDuration)
				{
					resultTrackLists.Add(currentTrackList);
					currentTrackList.RemoveAll();

					currentDuration = 0;

					if (cfg.repeatEnd && i < inputTracks.Length() - 1) AddPreviousPartRepeat(resultTrackLists, currentTrackList, currentDuration, durationRate, cfg.repeatSeconds);
				}
			}
			else
			{
				Track	 trackToAdd	  = track;
				Int64	 trackToAddLength = 0;

				if	(trackToAdd.length	 > 0) trackToAddLength = trackToAdd.length;
				else if (trackToAdd.approxLength > 0) trackToAddLength = trackToAdd.approxLength;

				while (currentDuration + trackDuration > targetDuration)
				{
					Track	 cutTrack	  = trackToAdd;
					Int64	 cutTrackDuration = targetDuration - currentDuration;

					cutTrack.length = cutTrackDuration * cutTrack.GetFormat().rate / durationRate;

					if (trackToAddLength - cutTrack.length < cutTrack.GetFormat().rate / 8) cutTrack.length = trackToAddLength;

					currentTrackList.Add(cutTrack);
					resultTrackLists.Add(currentTrackList);
					currentTrackList.RemoveAll();

					currentDuration = 0;
					trackDuration  -= cutTrackDuration;

					trackToAdd.sampleOffset += cutTrack.length;

					if	(trackToAdd.length	 > 0) trackToAdd.length	      -= cutTrack.length;
					else if (trackToAdd.approxLength > 0) trackToAdd.approxLength -= cutTrack.length;

					if (cfg.repeatEnd) AddPreviousPartRepeat(resultTrackLists, currentTrackList, currentDuration, durationRate, cfg.repeatSeconds);
				}

				if (trackToAddLength > 0) currentTrackList.Add(trackToAdd);

				currentDuration += trackDuration;
			}
		}
		else if (cfg.splitMode == SplitterModeMetadata)
		{
			String	 metadataString = Utilities::GetOutputFileName(track, cfg.metadataPattern, NIL, False, encoderID, False, True, False, False);

			if (metadataString != currentMetadataString)
			{
				if (currentTrackList.Length() > 0)
				{
					resultTrackLists.Add(currentTrackList);
					currentTrackList.RemoveAll();

					if (cfg.repeatEnd) AddPreviousPartRepeat(resultTrackLists, currentTrackList, currentDuration, durationRate, cfg.repeatSeconds);
				}

				currentMetadataString = metadataString;
			}

			currentTrackList.Add(track);
		}
	}

	if (currentTrackList.Length() > 0) resultTrackLists.Add(currentTrackList);

	foreach (const Array<Track> &trackList, resultTrackLists)
	{
		Track	 resultTrack = GetIdentifyingTrack(trackList, cfg.repeatEnd, cfg.repeatSeconds);

		resultTrack.length	 = 0;
		resultTrack.approxLength = 0;

		foreach (const Track &t, trackList)
		{
			if	(t.length	> 0) resultTrack.length	      += t.length	* resultTrack.GetFormat().rate / t.GetFormat().rate;
			else if (t.approxLength > 0) resultTrack.approxLength += t.approxLength * resultTrack.GetFormat().rate / t.GetFormat().rate;
		}

		if (resultTrack.approxLength > 0)
		{
			resultTrack.approxLength += resultTrack.length;
			resultTrack.length	  = -1;
		}

		SplitterPartPreview	 preview;

		preview.consolidatedTrack = resultTrack;
		preview.sourceTracks	  = trackList;

		previews.Add(preview);
	}

	return previews;
}

Bool freac::SplitterEngine::ScheduleSplitConversions(const Array<Track> &inputTracks, const SplitterConfig &cfg)
{
	BoCA::Config	*config = BoCA::Config::Get();

	cfg.SaveToConfig(config);

	Array<SplitterPartPreview>	 parts = ComputeSplitParts(inputTracks, cfg);

	if (parts.Length() == 0) return False;

	Bool	 warnLossyToLossless = config->GetIntValue(Config::CategorySettingsID, Config::SettingsWarnLossyToLosslessID, Config::SettingsWarnLossyToLosslessDefault);
	Bool	 encodeToSingleFile  = config->GetIntValue(Config::CategorySettingsID, Config::SettingsEncodeToSingleFileID, Config::SettingsEncodeToSingleFileDefault);
	Bool	 writeToInputDir     = config->GetIntValue(Config::CategorySettingsID, Config::SettingsWriteToInputDirectoryID, Config::SettingsWriteToInputDirectoryDefault);
	String	 singleFileName	     = config->GetStringValue(Config::CategorySettingsID, Config::SettingsSingleFilenameID, Config::SettingsSingleFilenameDefault);
	String	 fileNamePattern     = config->GetStringValue(Config::CategorySettingsID, Config::SettingsEncoderFilenamePatternID, Config::SettingsEncoderFilenamePatternDefault);

	config->SetIntValue(Config::CategorySettingsID, Config::SettingsEncodeToSingleFileID, True);
	config->SetIntValue(Config::CategorySettingsID, Config::SettingsWriteToInputDirectoryID, False);
	config->SetStringValue(Config::CategorySettingsID, Config::SettingsEncoderFilenamePatternID, cfg.filenamePattern);

	Bool	 aborted = False;
	String	 fileNames;

	foreach (const SplitterPartPreview &part, parts)
	{
		const Track	&track		 = GetIdentifyingTrack(part.sourceTracks, cfg.repeatEnd, cfg.repeatSeconds);
		String		 defaultFileName = Utilities::GetOutputFileName(config, track);
		String		 baseFileName	 = String(defaultFileName).Head(defaultFileName.FindLast("."));
		String		 fileExtension	 = String(defaultFileName).Tail(defaultFileName.Length() - defaultFileName.FindLast("."));
		String		 outputFile	 = defaultFileName;
		Int		 count		 = 1;

		while (File(outputFile).Exists() || fileNames.Contains(outputFile)) outputFile = String(baseFileName).Append(" (").Append(String::FromInt(++count)).Append(")").Append(fileExtension);

		fileNames.Append(outputFile).Append("\n");

		config->SetStringValue(Config::CategorySettingsID, Config::SettingsSingleFilenameID, outputFile);

		Job	*job = new JobConvert(part.sourceTracks);

		if (job->RunPrecheck() != Success())
		{
			Object::DeleteObject(job);

			aborted = True;

			break;
		}

		config->SetIntValue(Config::CategorySettingsID, Config::SettingsWarnLossyToLosslessID, False);
	}

	config->SetIntValue(Config::CategorySettingsID, Config::SettingsWarnLossyToLosslessID, warnLossyToLossless);
	config->SetIntValue(Config::CategorySettingsID, Config::SettingsEncodeToSingleFileID, encodeToSingleFile);
	config->SetIntValue(Config::CategorySettingsID, Config::SettingsWriteToInputDirectoryID, writeToInputDir);
	config->SetStringValue(Config::CategorySettingsID, Config::SettingsSingleFilenameID, singleFileName);
	config->SetStringValue(Config::CategorySettingsID, Config::SettingsEncoderFilenamePatternID, fileNamePattern);

	return !aborted;
}
