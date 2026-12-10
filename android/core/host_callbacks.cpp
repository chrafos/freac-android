#include "host_callbacks.h"

#include <dialogs/overwrite.h>

using namespace freac::AndroidHost;

namespace freac
{
	namespace AndroidHost
	{
		static HostCallbacks	 g_callbacks = { NIL, NIL, NIL, NIL, NIL, NIL, NIL, NIL, NIL, NIL, NIL };
		static Threads::Mutex	 g_mutex;
	};
};

Void freac::AndroidHost::SetHostCallbacks(const HostCallbacks *hostCallbacks)
{
	Threads::Lock	 lock(g_mutex);

	if (hostCallbacks != NIL) g_callbacks = *hostCallbacks;
	else			    memset(&g_callbacks, 0, sizeof(g_callbacks));
}

const HostCallbacks *freac::AndroidHost::GetHostCallbacks()
{
	return &g_callbacks;
}

Bool freac::AndroidHost::ConfirmLossyToLossless(const String &message, Bool *doNotWarnAgain)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onConfirmLossyToLossless != NIL) return cb.onConfirmLossyToLossless(message, doNotWarnAgain, cb.userData);

	return True;
}

Int freac::AndroidHost::ConfirmOverwriteSingle(const String &outputFile, Bool *overwriteAll)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onConfirmOverwriteSingle != NIL) return cb.onConfirmOverwriteSingle(outputFile, overwriteAll, cb.userData);

	if (overwriteAll != NIL) *overwriteAll = True;

	return OverwriteYes;
}

Bool freac::AndroidHost::ConfirmOverwriteBatch(const Array<BoCA::Track> &existingTracks, Array<Int> &outActions, Int &outUserAction)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onConfirmOverwriteBatch != NIL) return cb.onConfirmOverwriteBatch(existingTracks, outActions, outUserAction, cb.userData);

	outUserAction = ConfirmOverwrite::Action::Confirm;
	outActions.RemoveAll();

	for (Int i = 0; i < existingTracks.Length(); i++) outActions.Add(ConfirmOverwrite::Action::Overwrite);

	return True;
}

Int freac::AndroidHost::SelectSingleFileFormat(const Array<BoCA::Format> &targetFormats)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onSelectSingleFileFormat != NIL) return cb.onSelectSingleFileFormat(targetFormats, cb.userData);

	return 0;
}

String freac::AndroidHost::RequestSingleOutputFile(const Array<BoCA::Track> &tracks, const String &defaultFileName)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onRequestSingleOutputFile != NIL) return cb.onRequestSingleOutputFile(tracks, defaultFileName, cb.userData);

	return defaultFileName;
}

Void freac::AndroidHost::NotifyMessage(Int kind, const String &text)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onMessage != NIL) cb.onMessage(kind, text, cb.userData);
}

Void freac::AndroidHost::NotifyJobErrors(const Array<String> &errors, const Array<String> &warnings)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onJobErrors != NIL) cb.onJobErrors(errors, warnings, cb.userData);
}

Void freac::AndroidHost::NotifyJobStatus(Int jobHandle, const String &text, Int progressPerMille, Int secondsLeft)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onJobStatus != NIL) cb.onJobStatus(jobHandle, text, progressPerMille, secondsLeft, cb.userData);
}

Void freac::AndroidHost::NotifyCDDBError(const String &queryString, const String &errorText)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onCDDBError != NIL) cb.onCDDBError(queryString, errorText, cb.userData);
}

Int freac::AndroidHost::SelectCDDBMatch(const Array<String> &categories, const Array<String> &titles, const Array<UnsignedInt32> &discIDs, Bool fuzzy)
{
	HostCallbacks	 cb;

	{
		Threads::Lock	 lock(g_mutex);

		cb = g_callbacks;
	}

	if (cb.onCDDBMultiMatch != NIL) return cb.onCDDBMultiMatch(categories, titles, discIDs, fuzzy, cb.userData);

	return 0;
}
