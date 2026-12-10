#ifndef H_FREAC_ANDROID_HOST_CALLBACKS
#define H_FREAC_ANDROID_HOST_CALLBACKS

#include <smooth.h>
#include <boca.h>

using namespace smooth;

namespace freac
{
	namespace AndroidHost
	{
		enum OverwriteDecision
		{
			OverwriteCancel = 0,
			OverwriteYes,
			OverwriteYesAll,
			OverwriteSkip
		};

		enum MessageKind
		{
			MessageInfo = 0,
			MessageWarning,
			MessageError
		};

		struct HostCallbacks
		{
			/* Optional callbacks implemented by JNI/Compose layer.
			 * Blocking prompts run on JobManager / worker threads and must be safe to block.
			 */
			Bool		(*onConfirmLossyToLossless)(const String &message, Bool *doNotWarnAgain, Void *userData);
			Int		(*onConfirmOverwriteSingle)(const String &outputFile, Bool *overwriteAll, Void *userData);
			Bool		(*onConfirmOverwriteBatch)(const Array<BoCA::Track> &existingTracks, Array<Int> &outActions, Int &outUserAction, Void *userData);
			Int		(*onSelectSingleFileFormat)(const Array<BoCA::Format> &targetFormats, Void *userData);
			String		(*onRequestSingleOutputFile)(const Array<BoCA::Track> &tracks, const String &defaultFileName, Void *userData);

			Void		(*onMessage)(Int kind, const String &text, Void *userData);
			Void		(*onJobErrors)(const Array<String> &errors, const Array<String> &warnings, Void *userData);

			Void		(*onJobStatus)(Int jobHandle, const String &text, Int progressPerMille, Int secondsLeft, Void *userData);

			Void		(*onCDDBError)(const String &queryString, const String &errorText, Void *userData);
			Int		(*onCDDBMultiMatch)(const Array<String> &categories, const Array<String> &titles, const Array<UnsignedInt32> &discIDs, Bool fuzzy, Void *userData);

			Void		*userData;
		};

		Void			 SetHostCallbacks(const HostCallbacks *hostCallbacks);
		const HostCallbacks	*GetHostCallbacks();

		Bool			 ConfirmLossyToLossless(const String &message, Bool *doNotWarnAgain);
		Int			 ConfirmOverwriteSingle(const String &outputFile, Bool *overwriteAll);
		Bool			 ConfirmOverwriteBatch(const Array<BoCA::Track> &existingTracks, Array<Int> &outActions, Int &outUserAction);
		Int			 SelectSingleFileFormat(const Array<BoCA::Format> &targetFormats);
		String			 RequestSingleOutputFile(const Array<BoCA::Track> &tracks, const String &defaultFileName);

		Void			 NotifyMessage(Int kind, const String &text);
		Void			 NotifyJobErrors(const Array<String> &errors, const Array<String> &warnings);
		Void			 NotifyJobStatus(Int jobHandle, const String &text, Int progressPerMille, Int secondsLeft);

		Void			 NotifyCDDBError(const String &queryString, const String &errorText);
		Int			 SelectCDDBMatch(const Array<String> &categories, const Array<String> &titles, const Array<UnsignedInt32> &discIDs, Bool fuzzy);
	};
};

#endif
