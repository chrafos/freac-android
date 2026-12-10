#ifndef H_FREAC_ANDROID_SPLITTER_ENGINE
#define H_FREAC_ANDROID_SPLITTER_ENGINE

#include <smooth.h>
#include <boca.h>

using namespace smooth;

namespace freac
{
	enum SplitterMode
	{
		SplitterModeTime     = 0,
		SplitterModeParts    = 1,
		SplitterModeMetadata = 2
	};

	enum SplitterDurationUnit
	{
		SplitterUnitSeconds = 0,
		SplitterUnitMinutes = 1,
		SplitterUnitHours   = 2
	};

	enum SplitterDurationMode
	{
		SplitterDurationAtMost      = 0,
		SplitterDurationApproximate = 1
	};

	struct SplitterConfig
	{
		Int	 splitMode;
		Bool	 splitAtTracks;

		Int	 partDuration;
		Int	 durationUnit;
		Int	 durationMode;

		Int	 numberOfParts;

		Bool	 repeatEnd;
		Int	 repeatSeconds;

		String	 metadataPattern;
		String	 filenamePattern;

		SplitterConfig();
		static SplitterConfig	 LoadFromConfig(const BoCA::Config *config);
		Void			 SaveToConfig(BoCA::Config *config) const;
	};

	struct SplitterPartPreview
	{
		BoCA::Track		 consolidatedTrack;
		Array<BoCA::Track>	 sourceTracks;
	};

	class SplitterEngine
	{
		private:
			static Int64		 GetTrackDuration(const BoCA::Track &track, Int durationRate);
			static Void		 AddPreviousPartRepeat(const Array<Array<BoCA::Track> > &resultTrackLists, Array<BoCA::Track> &currentTrackList, Int64 &currentDuration, Int durationRate, Int repeatSeconds);
			static const BoCA::Track &GetIdentifyingTrack(const Array<BoCA::Track> &trackList, Bool repeatEnd, Int repeatSeconds);
		public:
			static Array<SplitterPartPreview>	 ComputeSplitParts(const Array<BoCA::Track> &inputTracks, const SplitterConfig &cfg);
			static Bool				 ScheduleSplitConversions(const Array<BoCA::Track> &inputTracks, const SplitterConfig &cfg);
	};
};

#endif
