#include "freac_jni_bridge.h"

#include <mutex>
#include <vector>
#include <cstring>

#include <smooth.h>
#include <boca.h>

#include <freac.h>
#include <config.h>
#include <player.h>
#include <utilities.h>
#include <engine/converter.h>
#include <jobs/engine/convert.h>
#include <jobs/jobmanager.h>
#include <cddb/cddbinfo.h>

#include "freac_android_context.h"
#include "android_joblist.h"
#include "host_callbacks.h"
#include "splitter_engine.h"
#include "cddb_service.h"
#include "cpu_topology.h"
#include "component_config_ids.h"

using namespace smooth;
using namespace BoCA;
using namespace BoCA::AS;

namespace
{
	JavaVM		*g_jvm = nullptr;
	jobject		 g_bridgeObj = nullptr;
	std::mutex	 g_bridgeMutex;

	freac::Player	*g_player = nullptr;
	std::mutex	 g_playerMutex;

	/* Cached Java bridge method IDs (resolved once during attachCallbackBridge) */
	jmethodID	 g_midOnJobStatus = nullptr;
	jmethodID	 g_midOnJobErrors = nullptr;
	jmethodID	 g_midOnMessage = nullptr;
	jmethodID	 g_midOnStartEncoding = nullptr;
	jmethodID	 g_midOnFinishEncoding = nullptr;
	jmethodID	 g_midOnEncodeTrack = nullptr;
	jmethodID	 g_midOnConversionProgress = nullptr;
	jmethodID	 g_midOnJoblistChanged = nullptr;
	jmethodID	 g_midOnPlayerState = nullptr;
	jmethodID	 g_midOnPlayerProgress = nullptr;
	jmethodID	 g_midOnConfirmLossyToLossless = nullptr;
	jmethodID	 g_midOnConfirmOverwriteSingle = nullptr;
	jmethodID	 g_midOnConfirmOverwriteBatch = nullptr;
	jmethodID	 g_midOnSelectSingleFileFormat = nullptr;
	jmethodID	 g_midOnRequestSingleOutputFile = nullptr;
	jmethodID	 g_midOnCDDBError = nullptr;
	jmethodID	 g_midOnCDDBMultiMatch = nullptr;

	class ScopedJniEnv
	{
		public:
			JNIEnv	*env;
			bool	 attached;

			ScopedJniEnv() : env(nullptr), attached(false)
			{
				if (!g_jvm) return;
				jint res = g_jvm->GetEnv(reinterpret_cast<void **>(&env), JNI_VERSION_1_6);
				if (res == JNI_EDETACHED)
				{
					if (g_jvm->AttachCurrentThread(&env, nullptr) == JNI_OK) attached = true;
				}
			}

			~ScopedJniEnv()
			{
				if (attached && g_jvm) g_jvm->DetachCurrentThread();
			}
	};

	jstring ToJString(JNIEnv *env, const smooth::String &s)
	{
		if (s == NIL) return env->NewStringUTF("");
		const char *utf8 = static_cast<const char *>(s.ConvertTo("UTF-8"));
		return env->NewStringUTF(utf8 ? utf8 : "");
	}

	smooth::String FromJString(JNIEnv *env, jstring str)
	{
		if (!str) return NIL;
		const char *utf = env->GetStringUTFChars(str, nullptr);
		if (!utf) return NIL;
		smooth::String::InputFormat fmt("UTF-8");
		smooth::String out(utf);
		env->ReleaseStringUTFChars(str, utf);
		return out;
	}

	/* JSON escaping helper so Track / Component / Protocol serialization is zero-dependency */
	std::string JsonEscape(const char *s)
	{
		if (!s) return "";
		std::string out;
		for (const unsigned char *p = reinterpret_cast<const unsigned char *>(s); *p; ++p)
		{
			switch (*p)
			{
				case '\"': out += "\\\""; break;
				case '\\': out += "\\\\"; break;
				case '\b': out += "\\b"; break;
				case '\f': out += "\\f"; break;
				case '\n': out += "\\n"; break;
				case '\r': out += "\\r"; break;
				case '\t': out += "\\t"; break;
				default:
					if (*p < 0x20)
					{
						char buf[8];
						snprintf(buf, sizeof(buf), "\\u%04x", *p);
						out += buf;
					}
					else
					{
						out += static_cast<char>(*p);
					}
					break;
			}
		}
		return out;
	}

	std::string JsonEscape(const smooth::String &s)
	{
		if (s == NIL) return "";
		const char *utf8 = static_cast<const char *>(s.ConvertTo("UTF-8"));
		return JsonEscape(utf8);
	}

	std::string TrackToJson(const Track &t, bool marked)
	{
		const Info	&info = t.GetInfo();
		const Format	&fmt  = t.GetFormat();

		std::string j = "{";
		j += "\"trackId\":" + std::to_string(t.GetTrackID()) + ",";
		j += "\"marked\":" + std::string(marked ? "true" : "false") + ",";
		j += "\"fileName\":\"" + JsonEscape(t.fileName) + "\",";
		j += "\"outputFile\":\"" + JsonEscape(t.outputFile) + "\",";
		j += "\"decoderId\":\"" + JsonEscape(t.decoderID) + "\",";
		j += "\"artist\":\"" + JsonEscape(info.artist) + "\",";
		j += "\"title\":\"" + JsonEscape(info.title) + "\",";
		j += "\"album\":\"" + JsonEscape(info.album) + "\",";
		j += "\"albumArtist\":\"" + JsonEscape(info.GetOtherInfo(INFO_ALBUMARTIST)) + "\",";
		j += "\"genre\":\"" + JsonEscape(info.genre) + "\",";
		j += "\"comment\":\"" + JsonEscape(info.comment) + "\",";
		j += "\"year\":" + std::to_string(info.year) + ",";
		j += "\"track\":" + std::to_string(info.track) + ",";
		j += "\"numTracks\":" + std::to_string(info.numTracks) + ",";
		j += "\"disc\":" + std::to_string(info.disc) + ",";
		j += "\"numDiscs\":" + std::to_string(info.numDiscs) + ",";
		j += "\"length\":" + std::to_string(t.length) + ",";
		j += "\"approxLength\":" + std::to_string(t.approxLength) + ",";
		j += "\"fileSize\":" + std::to_string(t.fileSize) + ",";
		j += "\"isCDTrack\":" + std::string(t.isCDTrack ? "true" : "false") + ",";
		j += "\"drive\":" + std::to_string(static_cast<int>(t.drive)) + ",";
		j += "\"cdTrack\":" + std::to_string(static_cast<int>(t.cdTrack)) + ",";
		j += "\"discId\":" + std::to_string(t.discid) + ",";
		j += "\"lossless\":" + std::string(t.lossless ? "true" : "false") + ",";
		j += "\"hasCoverArt\":" + std::string(t.pictures.Length() > 0 ? "true" : "false") + ",";
		j += "\"rate\":" + std::to_string(fmt.rate) + ",";
		j += "\"bits\":" + std::to_string(fmt.bits) + ",";
		j += "\"channels\":" + std::to_string(fmt.channels) + ",";
		j += "\"floatFormat\":" + std::string(fmt.fp ? "true" : "false") + ",";
		j += "\"trackGain\":\"" + JsonEscape(info.track_gain) + "\",";
		j += "\"albumGain\":\"" + JsonEscape(info.album_gain) + "\"";
		j += "}";
		return j;
	}

	/* Signal observer connecting freac_core/BoCA signals to Java callbacks */
	class JniSignalObserver : public Object
	{
		public:
			void ConnectAll()
			{
				BoCA::JobList *jl = BoCA::JobList::Get();
				jl->onApplicationAddTrack.Connect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationModifyTrack.Connect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationRemoveTrack.Connect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationSelectTrack.Connect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationMarkTrack.Connect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationUnmarkTrack.Connect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationRemoveAllTracks.Connect(&JniSignalObserver::OnJoblistReset, this);

				freac::JobConvert::onStartEncoding.Connect(&JniSignalObserver::OnStartEncoding, this);
				freac::JobConvert::onFinishEncoding.Connect(&JniSignalObserver::OnFinishEncoding, this);
				freac::JobConvert::onEncodeTrack.Connect(&JniSignalObserver::OnEncodeTrack, this);
				freac::JobConvert::onReportProgress.Connect(&JniSignalObserver::OnReportProgress, this);
			}

			void DisconnectAll()
			{
				BoCA::JobList *jl = BoCA::JobList::Get();
				jl->onApplicationAddTrack.Disconnect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationModifyTrack.Disconnect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationRemoveTrack.Disconnect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationSelectTrack.Disconnect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationMarkTrack.Disconnect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationUnmarkTrack.Disconnect(&JniSignalObserver::OnJoblistTrack, this);
				jl->onApplicationRemoveAllTracks.Disconnect(&JniSignalObserver::OnJoblistReset, this);

				freac::JobConvert::onStartEncoding.Disconnect(&JniSignalObserver::OnStartEncoding, this);
				freac::JobConvert::onFinishEncoding.Disconnect(&JniSignalObserver::OnFinishEncoding, this);
				freac::JobConvert::onEncodeTrack.Disconnect(&JniSignalObserver::OnEncodeTrack, this);
				freac::JobConvert::onReportProgress.Disconnect(&JniSignalObserver::OnReportProgress, this);
			}

			Void OnJoblistTrack(const Track &)
			{
				EmitJoblistChanged();
			}

			Void OnJoblistReset()
			{
				EmitJoblistChanged();
			}

			Void OnStartEncoding()
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnStartEncoding) return;
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnStartEncoding);
			}

			Void OnFinishEncoding(Bool cancelled)
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnFinishEncoding) return;
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnFinishEncoding, static_cast<jboolean>(cancelled != False));
			}

			Void OnEncodeTrack(const Track &track, const String &decoderName, const String &encoderName, freac::ConversionStep step)
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnEncodeTrack) return;
				jstring jFile = ToJString(sc.env, track.GetInfo().title != NIL ? track.GetInfo().title : track.fileName);
				jstring jDec  = ToJString(sc.env, decoderName);
				jstring jEnc  = ToJString(sc.env, encoderName);
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnEncodeTrack,
						       static_cast<jint>(track.GetTrackID()),
						       jFile, jDec, jEnc, static_cast<jint>(step));
				sc.env->DeleteLocalRef(jFile);
				sc.env->DeleteLocalRef(jDec);
				sc.env->DeleteLocalRef(jEnc);
			}

			Void OnReportProgress(Int trackProgress, Int trackSecondsLeft, Int totalProgress, Int totalSecondsLeft)
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnConversionProgress) return;
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnConversionProgress,
						       static_cast<jint>(trackProgress),
						       static_cast<jint>(trackSecondsLeft),
						       static_cast<jint>(totalProgress),
						       static_cast<jint>(totalSecondsLeft));
			}

			Void OnPlayerPlay(const Track &t)
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnPlayerState) return;
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnPlayerState,
						       static_cast<jint>(t.GetTrackID()),
						       JNI_TRUE,
						       JNI_FALSE);
			}

			Void OnPlayerProgress(Int progress)
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnPlayerProgress) return;
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnPlayerProgress, static_cast<jint>(progress));
			}

			Void OnPlayerFinish(const Track &t)
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnPlayerState) return;
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnPlayerState,
						       static_cast<jint>(t.GetTrackID()),
						       JNI_FALSE,
						       JNI_FALSE);
			}

		private:
			void EmitJoblistChanged()
			{
				ScopedJniEnv sc;
				if (!sc.env || !g_bridgeObj || !g_midOnJoblistChanged) return;
				sc.env->CallVoidMethod(g_bridgeObj, g_midOnJoblistChanged);
			}
	};

	JniSignalObserver *g_observer = nullptr;

	/* HostCallbacks implementation forwarding blocking prompts & status events to Kotlin */
	Bool HostConfirmLossyToLossless(const String &message, Bool *doNotWarnAgain, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnConfirmLossyToLossless) return True;

		jstring jMsg = ToJString(sc.env, message);
		jint res = sc.env->CallIntMethod(g_bridgeObj, g_midOnConfirmLossyToLossless, jMsg);
		sc.env->DeleteLocalRef(jMsg);

		/* Return encoding: 0 = Cancel, 1 = Proceed, 2 = Proceed + Do not warn again */
		if (doNotWarnAgain) *doNotWarnAgain = (res == 2) ? True : False;
		return (res >= 1) ? True : False;
	}

	Int HostConfirmOverwriteSingle(const String &outputFile, Bool *overwriteAll, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnConfirmOverwriteSingle)
		{
			if (overwriteAll) *overwriteAll = True;
			return freac::AndroidHost::OverwriteYes;
		}

		jstring jOut = ToJString(sc.env, outputFile);
		jint res = sc.env->CallIntMethod(g_bridgeObj, g_midOnConfirmOverwriteSingle, jOut);
		sc.env->DeleteLocalRef(jOut);

		if (overwriteAll && res == freac::AndroidHost::OverwriteYesAll) *overwriteAll = True;
		return static_cast<Int>(res);
	}

	Bool HostConfirmOverwriteBatch(const Array<Track> &existingTracks, Array<Int> &outActions, Int &outUserAction, Void *)
	{
		ScopedJniEnv sc;
		outActions.RemoveAll();
		if (!sc.env || !g_bridgeObj || !g_midOnConfirmOverwriteBatch)
		{
			outUserAction = 0;
			for (Int i = 0; i < existingTracks.Length(); i++) outActions.Add(1);
			return True;
		}

		jobjectArray jFiles = sc.env->NewObjectArray(existingTracks.Length(), sc.env->FindClass("java/lang/String"), nullptr);
		for (Int i = 0; i < existingTracks.Length(); i++)
		{
			jstring jf = ToJString(sc.env, existingTracks.GetNth(i).outputFile);
			sc.env->SetObjectArrayElement(jFiles, i, jf);
			sc.env->DeleteLocalRef(jf);
		}

		jintArray jRes = static_cast<jintArray>(sc.env->CallObjectMethod(g_bridgeObj, g_midOnConfirmOverwriteBatch, jFiles));
		sc.env->DeleteLocalRef(jFiles);

		if (!jRes)
		{
			outUserAction = 1; // Cancel
			return False;
		}

		jsize len = sc.env->GetArrayLength(jRes);
		jint *elems = sc.env->GetIntArrayElements(jRes, nullptr);
		/* Convention: last element (or len == 0) carries userAction (0=Confirm, 1=Cancel) */
		outUserAction = (len > existingTracks.Length()) ? elems[existingTracks.Length()] : 0;
		for (Int i = 0; i < existingTracks.Length(); i++)
		{
			outActions.Add(i < len ? elems[i] : 1);
		}
		sc.env->ReleaseIntArrayElements(jRes, elems, JNI_ABORT);
		sc.env->DeleteLocalRef(jRes);
		return (outUserAction == 0) ? True : False;
	}

	Int HostSelectSingleFileFormat(const Array<Format> &targetFormats, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnSelectSingleFileFormat) return 0;

		std::string json = "[";
		for (Int i = 0; i < targetFormats.Length(); i++)
		{
			const Format &f = targetFormats.GetNth(i);
			if (i > 0) json += ",";
			json += "{\"rate\":" + std::to_string(f.rate) +
				",\"bits\":" + std::to_string(f.bits) +
				",\"channels\":" + std::to_string(f.channels) +
				",\"float\":" + std::string(f.fp ? "true" : "false") + "}";
		}
		json += "]";

		jstring jFormats = sc.env->NewStringUTF(json.c_str());
		jint idx = sc.env->CallIntMethod(g_bridgeObj, g_midOnSelectSingleFileFormat, jFormats);
		sc.env->DeleteLocalRef(jFormats);
		return static_cast<Int>(idx);
	}

	String HostRequestSingleOutputFile(const Array<Track> &, const String &defaultFileName, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnRequestSingleOutputFile) return defaultFileName;

		jstring jDef = ToJString(sc.env, defaultFileName);
		jstring jRet = static_cast<jstring>(sc.env->CallObjectMethod(g_bridgeObj, g_midOnRequestSingleOutputFile, jDef));
		sc.env->DeleteLocalRef(jDef);

		String result = FromJString(sc.env, jRet);
		if (jRet) sc.env->DeleteLocalRef(jRet);
		return result;
	}

	Void HostOnMessage(Int kind, const String &text, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnMessage) return;
		jstring jText = ToJString(sc.env, text);
		sc.env->CallVoidMethod(g_bridgeObj, g_midOnMessage, static_cast<jint>(kind), jText);
		sc.env->DeleteLocalRef(jText);
	}

	Void HostOnJobErrors(const Array<String> &errors, const Array<String> &warnings, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnJobErrors) return;

		jclass strCls = sc.env->FindClass("java/lang/String");
		jobjectArray jErr = sc.env->NewObjectArray(errors.Length(), strCls, nullptr);
		jobjectArray jWarn = sc.env->NewObjectArray(warnings.Length(), strCls, nullptr);

		for (Int i = 0; i < errors.Length(); i++)
		{
			jstring s = ToJString(sc.env, errors.GetNth(i));
			sc.env->SetObjectArrayElement(jErr, i, s);
			sc.env->DeleteLocalRef(s);
		}
		for (Int i = 0; i < warnings.Length(); i++)
		{
			jstring s = ToJString(sc.env, warnings.GetNth(i));
			sc.env->SetObjectArrayElement(jWarn, i, s);
			sc.env->DeleteLocalRef(s);
		}

		sc.env->CallVoidMethod(g_bridgeObj, g_midOnJobErrors, jErr, jWarn);
		sc.env->DeleteLocalRef(jErr);
		sc.env->DeleteLocalRef(jWarn);
	}

	Void HostOnJobStatus(Int jobHandle, const String &text, Int progressPerMille, Int secondsLeft, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnJobStatus) return;
		jstring jText = ToJString(sc.env, text);
		sc.env->CallVoidMethod(g_bridgeObj, g_midOnJobStatus,
				       static_cast<jint>(jobHandle), jText,
				       static_cast<jint>(progressPerMille), static_cast<jint>(secondsLeft));
		sc.env->DeleteLocalRef(jText);
	}

	Void HostOnCDDBError(const String &queryString, const String &errorText, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnCDDBError) return;
		jstring jQ = ToJString(sc.env, queryString);
		jstring jE = ToJString(sc.env, errorText);
		sc.env->CallVoidMethod(g_bridgeObj, g_midOnCDDBError, jQ, jE);
		sc.env->DeleteLocalRef(jQ);
		sc.env->DeleteLocalRef(jE);
	}

	Int HostSelectCDDBMatch(const Array<String> &categories, const Array<String> &titles, const Array<UnsignedInt32> &discIDs, Bool fuzzy, Void *)
	{
		ScopedJniEnv sc;
		if (!sc.env || !g_bridgeObj || !g_midOnCDDBMultiMatch) return 0;

		std::string json = "[";
		for (Int i = 0; i < titles.Length(); i++)
		{
			if (i > 0) json += ",";
			json += "{\"category\":\"" + JsonEscape(i < categories.Length() ? categories.GetNth(i) : String()) + "\","
				"\"title\":\"" + JsonEscape(titles.GetNth(i)) + "\","
				"\"discId\":" + std::to_string(i < discIDs.Length() ? discIDs.GetNth(i) : 0) + "}";
		}
		json += "]";

		jstring jMatches = sc.env->NewStringUTF(json.c_str());
		jint idx = sc.env->CallIntMethod(g_bridgeObj, g_midOnCDDBMultiMatch, jMatches, static_cast<jboolean>(fuzzy != False));
		sc.env->DeleteLocalRef(jMatches);
		return static_cast<Int>(idx);
	}
};

JavaVM *freac::JniBridge::GetJavaVM() { return g_jvm; }
jobject freac::JniBridge::GetBridgeObject() { return g_bridgeObj; }

std::string freac::JniBridge::JStringToUtf8(JNIEnv *env, jstring str)
{
	if (!str) return "";
	const char *utf = env->GetStringUTFChars(str, nullptr);
	if (!utf) return "";
	std::string res(utf);
	env->ReleaseStringUTFChars(str, utf);
	return res;
}

jstring freac::JniBridge::Utf8ToJString(JNIEnv *env, const char *utf8)
{
	return env->NewStringUTF(utf8 ? utf8 : "");
}

extern "C" JNIEXPORT jint JNICALL JNI_OnLoad(JavaVM *vm, void *)
{
	g_jvm = vm;
	return JNI_VERSION_1_6;
}

/* -------------------------------------------------------------------------
 * Engine Lifecycle & Callbacks
 * ------------------------------------------------------------------------- */
extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeInitEngine(
	JNIEnv *env, jobject thiz,
	jstring jAppDir, jstring jDataDir, jstring jCacheDir,
	jstring jResDir, jstring jTempDir, jstring jDefaultOutDir)
{
	std::lock_guard<std::mutex> lock(g_bridgeMutex);

	if (g_bridgeObj) env->DeleteGlobalRef(g_bridgeObj);
	g_bridgeObj = env->NewGlobalRef(thiz);

	jclass cls = env->GetObjectClass(thiz);
	g_midOnJobStatus               = env->GetMethodID(cls, "onJobStatus", "(ILjava/lang/String;II)V");
	g_midOnJobErrors               = env->GetMethodID(cls, "onJobErrors", "([Ljava/lang/String;[Ljava/lang/String;)V");
	g_midOnMessage                 = env->GetMethodID(cls, "onMessage", "(ILjava/lang/String;)V");
	g_midOnStartEncoding           = env->GetMethodID(cls, "onStartEncoding", "()V");
	g_midOnFinishEncoding          = env->GetMethodID(cls, "onFinishEncoding", "(Z)V");
	g_midOnEncodeTrack             = env->GetMethodID(cls, "onEncodeTrack", "(ILjava/lang/String;Ljava/lang/String;Ljava/lang/String;I)V");
	g_midOnConversionProgress      = env->GetMethodID(cls, "onConversionProgress", "(IIII)V");
	g_midOnJoblistChanged          = env->GetMethodID(cls, "onJoblistChanged", "()V");
	g_midOnPlayerState             = env->GetMethodID(cls, "onPlayerState", "(IZZ)V");
	g_midOnPlayerProgress          = env->GetMethodID(cls, "onPlayerProgress", "(I)V");
	g_midOnConfirmLossyToLossless  = env->GetMethodID(cls, "onConfirmLossyToLossless", "(Ljava/lang/String;)I");
	g_midOnConfirmOverwriteSingle  = env->GetMethodID(cls, "onConfirmOverwriteSingle", "(Ljava/lang/String;)I");
	g_midOnConfirmOverwriteBatch   = env->GetMethodID(cls, "onConfirmOverwriteBatch", "([Ljava/lang/String;)[I");
	g_midOnSelectSingleFileFormat  = env->GetMethodID(cls, "onSelectSingleFileFormat", "(Ljava/lang/String;)I");
	g_midOnRequestSingleOutputFile = env->GetMethodID(cls, "onRequestSingleOutputFile", "(Ljava/lang/String;)Ljava/lang/String;");
	g_midOnCDDBError               = env->GetMethodID(cls, "onCDDBError", "(Ljava/lang/String;Ljava/lang/String;)V");
	g_midOnCDDBMultiMatch          = env->GetMethodID(cls, "onCDDBMultiMatch", "(Ljava/lang/String;Z)I");
	env->DeleteLocalRef(cls);

	freac::AndroidHost::HostCallbacks cb = {};
	cb.onConfirmLossyToLossless  = &HostConfirmLossyToLossless;
	cb.onConfirmOverwriteSingle  = &HostConfirmOverwriteSingle;
	cb.onConfirmOverwriteBatch   = &HostConfirmOverwriteBatch;
	cb.onSelectSingleFileFormat  = &HostSelectSingleFileFormat;
	cb.onRequestSingleOutputFile = &HostRequestSingleOutputFile;
	cb.onMessage                 = &HostOnMessage;
	cb.onJobErrors               = &HostOnJobErrors;
	cb.onJobStatus               = &HostOnJobStatus;
	cb.onCDDBError               = &HostOnCDDBError;
	cb.onCDDBMultiMatch          = &HostSelectCDDBMatch;
	freac::AndroidHost::SetHostCallbacks(&cb);

	freac::AndroidEngineContext::Init(
		FromJString(env, jAppDir),
		FromJString(env, jDataDir),
		FromJString(env, jCacheDir),
		FromJString(env, jResDir),
		FromJString(env, jTempDir),
		FromJString(env, jDefaultOutDir));

	if (!g_observer)
	{
		g_observer = new JniSignalObserver();
		g_observer->ConnectAll();
	}

	{
		std::lock_guard<std::mutex> plock(g_playerMutex);
		if (!g_player)
		{
			g_player = new freac::Player();
			g_player->onPlay.Connect(&JniSignalObserver::OnPlayerPlay, g_observer);
			g_player->onProgress.Connect(&JniSignalObserver::OnPlayerProgress, g_observer);
			g_player->onFinish.Connect(&JniSignalObserver::OnPlayerFinish, g_observer);
		}
	}
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeShutdownEngine(JNIEnv *env, jobject)
{
	std::lock_guard<std::mutex> lock(g_bridgeMutex);

	{
		std::lock_guard<std::mutex> plock(g_playerMutex);
		if (g_player)
		{
			g_player->Stop();
			if (g_observer)
			{
				g_player->onPlay.Disconnect(&JniSignalObserver::OnPlayerPlay, g_observer);
				g_player->onProgress.Disconnect(&JniSignalObserver::OnPlayerProgress, g_observer);
				g_player->onFinish.Disconnect(&JniSignalObserver::OnPlayerFinish, g_observer);
			}
			delete g_player;
			g_player = nullptr;
		}
	}

	if (g_observer)
	{
		g_observer->DisconnectAll();
		delete g_observer;
		g_observer = nullptr;
	}

	freac::AndroidHost::SetHostCallbacks(nullptr);
	freac::AndroidEngineContext::Shutdown();

	if (g_bridgeObj)
	{
		env->DeleteGlobalRef(g_bridgeObj);
		g_bridgeObj = nullptr;
	}
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeReloadExternalComponents(JNIEnv *, jobject)
{
	Registry::Get().ReloadExternalComponents();
}

/* -------------------------------------------------------------------------
 * BoCA Component Discovery & Config
 * ------------------------------------------------------------------------- */
extern "C" JNIEXPORT jstring JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetComponentsJson(JNIEnv *env, jobject)
{
	Registry &boca = Registry::Get();
	std::string json = "[";

	for (Int i = 0; i < boca.GetNumberOfComponents(); i++)
	{
		if (i > 0) json += ",";
		json += "{";
		json += "\"id\":\"" + JsonEscape(boca.GetComponentID(i)) + "\",";
		json += "\"name\":\"" + JsonEscape(boca.GetComponentName(i)) + "\",";
		json += "\"version\":\"" + JsonEscape(boca.GetComponentVersion(i)) + "\",";
		json += "\"type\":" + std::to_string(static_cast<int>(boca.GetComponentType(i))) + ",";
		json += "\"threadSafe\":" + std::string("true") + ",";

		json += "\"formats\":[";
		const Array<FileFormat *> &formats = boca.GetComponentFormats(i);
		for (Int f = 0; f < formats.Length(); f++)
		{
			FileFormat *fmt = formats.GetNth(f);
			if (f > 0) json += ",";
			json += "{\"name\":\"" + JsonEscape(fmt->GetName()) + "\","
				"\"lossless\":" + std::string(fmt->IsLossless() ? "true" : "false") + ","
				"\"extensions\":[";
			const Array<String> &exts = fmt->GetExtensions();
			for (Int e = 0; e < exts.Length(); e++)
			{
				if (e > 0) json += ",";
				json += "\"" + JsonEscape(exts.GetNth(e)) + "\"";
			}
			json += "]}";
		}
		json += "]}";
	}
	json += "]";
	return env->NewStringUTF(json.c_str());
}

extern "C" JNIEXPORT jint JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetConfigInt(JNIEnv *env, jobject, jstring jCat, jstring jKey, jint defVal)
{
	return BoCA::Config::Get()->GetIntValue(FromJString(env, jCat), FromJString(env, jKey), static_cast<Int>(defVal));
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeSetConfigInt(JNIEnv *env, jobject, jstring jCat, jstring jKey, jint val)
{
	BoCA::Config::Get()->SetIntValue(FromJString(env, jCat), FromJString(env, jKey), static_cast<Int>(val));
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetConfigString(JNIEnv *env, jobject, jstring jCat, jstring jKey, jstring jDef)
{
	return ToJString(env, BoCA::Config::Get()->GetStringValue(FromJString(env, jCat), FromJString(env, jKey), FromJString(env, jDef)));
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeSetConfigString(JNIEnv *env, jobject, jstring jCat, jstring jKey, jstring jVal)
{
	BoCA::Config::Get()->SetStringValue(FromJString(env, jCat), FromJString(env, jKey), FromJString(env, jVal));
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeSaveConfig(JNIEnv *, jobject)
{
	return BoCA::Config::Get()->SaveSettings() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetConfigProfilesJson(JNIEnv *env, jobject)
{
	BoCA::Config *cfg = BoCA::Config::Get();
	std::string json = "{\"active\":\"" + JsonEscape(cfg->GetConfigurationName()) + "\",\"profiles\":[";
	for (Int i = 0; i < cfg->GetNOfConfigurations(); i++)
	{
		if (i > 0) json += ",";
		json += "\"" + JsonEscape(cfg->GetNthConfigurationName(i)) + "\"";
	}
	json += "]}";
	return env->NewStringUTF(json.c_str());
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeSetActiveConfigProfile(JNIEnv *env, jobject, jstring jName)
{
	return BoCA::Config::Get()->SetActiveConfiguration(FromJString(env, jName)) == Success() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeAddConfigProfile(JNIEnv *env, jobject, jstring jName)
{
	return BoCA::Config::Get()->AddConfiguration(FromJString(env, jName)) == Success() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeRemoveConfigProfile(JNIEnv *env, jobject, jstring jName)
{
	return BoCA::Config::Get()->RemoveConfiguration(FromJString(env, jName)) == Success() ? JNI_TRUE : JNI_FALSE;
}

/* -------------------------------------------------------------------------
 * JobList Operations (supports SAF fd:// URIs & local paths)
 * ------------------------------------------------------------------------- */
extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeAddFiles(JNIEnv *env, jobject, jobjectArray jUris)
{
	if (!jUris) return JNI_FALSE;
	Array<String> files;
	jsize count = env->GetArrayLength(jUris);
	for (jsize i = 0; i < count; i++)
	{
		jstring jStr = static_cast<jstring>(env->GetObjectArrayElement(jUris, i));
		String s = FromJString(env, jStr);
		env->DeleteLocalRef(jStr);
		if (s != NIL) files.Add(s);
	}
	return freac::AndroidJobList::Get()->AddTracksByFileNames(files) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeAddByPattern(JNIEnv *env, jobject, jstring jDir, jstring jPattern, jboolean recursive)
{
	freac::AndroidJobList::Get()->AddTracksByPattern(FromJString(env, jDir), FromJString(env, jPattern), recursive ? True : False);
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetJoblistJson(JNIEnv *env, jobject)
{
	freac::AndroidJobList *jl = freac::AndroidJobList::Get();
	std::string json = "[";
	Int count = jl->GetNOfTracks();
	for (Int i = 0; i < count; i++)
	{
		if (i > 0) json += ",";
		json += TrackToJson(jl->GetNthTrack(i), jl->IsNthTrackMarked(i));
	}
	json += "]";
	return env->NewStringUTF(json.c_str());
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeSetTrackMarked(JNIEnv *, jobject, jint index, jboolean marked)
{
	freac::AndroidJobList::Get()->SetNthTrackMarked(static_cast<Int>(index), marked ? True : False);
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeRemoveTrackAt(JNIEnv *, jobject, jint index)
{
	freac::AndroidJobList::Get()->RemoveNthTrack(static_cast<Int>(index));
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeRemoveAllTracks(JNIEnv *, jobject)
{
	freac::AndroidJobList::Get()->StartJobRemoveAllTracks();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeSelectAll(JNIEnv *, jobject)
{
	freac::AndroidJobList::Get()->SelectAll();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeSelectNone(JNIEnv *, jobject)
{
	freac::AndroidJobList::Get()->SelectNone();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeToggleSelection(JNIEnv *, jobject)
{
	freac::AndroidJobList::Get()->ToggleSelection();
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeSavePlaylist(JNIEnv *env, jobject, jstring jFile)
{
	return freac::AndroidJobList::Get()->SaveToPlaylist(FromJString(env, jFile)) ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeUpdateTrackTags(
	JNIEnv *env, jobject, jint index,
	jstring jArtist, jstring jTitle, jstring jAlbum, jstring jAlbumArtist,
	jstring jGenre, jstring jComment, jint year, jint trackNum, jint numTracks,
	jint disc, jint numDiscs)
{
	freac::AndroidJobList *jl = freac::AndroidJobList::Get();
	if (index < 0 || index >= jl->GetNOfTracks()) return JNI_FALSE;

	Track t = jl->GetNthTrack(static_cast<Int>(index));
	Info info = t.GetInfo();
	info.artist    = FromJString(env, jArtist);
	info.title     = FromJString(env, jTitle);
	info.album     = FromJString(env, jAlbum);
	info.genre     = FromJString(env, jGenre);
	info.comment   = FromJString(env, jComment);
	info.year      = static_cast<Short>(year);
	info.track     = static_cast<Short>(trackNum);
	info.numTracks = static_cast<Short>(numTracks);
	info.disc      = static_cast<UnsignedByte>(disc);
	info.numDiscs  = static_cast<UnsignedByte>(numDiscs);
	info.SetOtherInfo(INFO_ALBUMARTIST, FromJString(env, jAlbumArtist));
	t.SetInfo(info);

	BoCA::JobList::Get()->onComponentModifyTrack.Emit(t);
	return JNI_TRUE;
}

extern "C" JNIEXPORT jbyteArray JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetTrackCoverArt(JNIEnv *env, jobject, jint index)
{
	freac::AndroidJobList *jl = freac::AndroidJobList::Get();
	if (index < 0 || index >= jl->GetNOfTracks()) return nullptr;
	const Track &t = jl->GetNthTrack(static_cast<Int>(index));
	if (t.pictures.Length() == 0) return nullptr;

	const Buffer<UnsignedByte> &buf = t.pictures.GetFirst().data;
	jbyteArray out = env->NewByteArray(buf.Size());
	if (out && buf.Size() > 0)
	{
		env->SetByteArrayRegion(out, 0, buf.Size(), reinterpret_cast<const jbyte *>(static_cast<const UnsignedByte *>(buf)));
	}
	return out;
}

/* -------------------------------------------------------------------------
 * Conversion Engine Controls
 * ------------------------------------------------------------------------- */
extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeStartConversion(JNIEnv *, jobject)
{
	Array<Track> tracks = freac::AndroidJobList::Get()->GetMarkedTracks();
	if (tracks.Length() == 0) return JNI_FALSE;

	freac::JobConvert *job = new freac::JobConvert(tracks, False);
	job->Schedule();
	return JNI_TRUE;
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativePauseConversion(JNIEnv *, jobject)
{
	freac::JobConvert::Pause();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeResumeConversion(JNIEnv *, jobject)
{
	freac::JobConvert::Resume();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeSkipTrackConversion(JNIEnv *, jobject)
{
	freac::JobConvert::Skip();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeStopConversion(JNIEnv *, jobject)
{
	freac::JobConvert::Stop();
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeIsConverting(JNIEnv *, jobject)
{
	return freac::JobConvert::IsConverting() ? JNI_TRUE : JNI_FALSE;
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeIsConversionPaused(JNIEnv *, jobject)
{
	return freac::JobConvert::IsPaused() ? JNI_TRUE : JNI_FALSE;
}

/* -------------------------------------------------------------------------
 * Batch File Splitter Engine
 * ------------------------------------------------------------------------- */
extern "C" JNIEXPORT jstring JNICALL
Java_org_freac_android_core_NativeBridge_nativePreviewSplitPartsJson(
	JNIEnv *env, jobject,
	jint splitMode, jboolean splitAtTracks, jint partDuration, jint durationUnit, jint durationMode,
	jint numberOfParts, jboolean repeatEnd, jint repeatSeconds,
	jstring jMetadataPattern, jstring jFilenamePattern)
{
	Array<Track> tracks = freac::AndroidJobList::Get()->GetMarkedTracks();
	freac::SplitterConfig cfg;
	cfg.splitMode       = static_cast<Int>(splitMode);
	cfg.splitAtTracks   = splitAtTracks ? True : False;
	cfg.partDuration    = static_cast<Int>(partDuration);
	cfg.durationUnit    = static_cast<Int>(durationUnit);
	cfg.durationMode    = static_cast<Int>(durationMode);
	cfg.numberOfParts   = static_cast<Int>(numberOfParts);
	cfg.repeatEnd       = repeatEnd ? True : False;
	cfg.repeatSeconds   = static_cast<Int>(repeatSeconds);
	cfg.metadataPattern = FromJString(env, jMetadataPattern);
	cfg.filenamePattern = FromJString(env, jFilenamePattern);

	Array<freac::SplitterPartPreview> parts = freac::SplitterEngine::ComputeSplitParts(tracks, cfg);
	std::string json = "[";
	for (Int i = 0; i < parts.Length(); i++)
	{
		const freac::SplitterPartPreview &p = parts.GetNth(i);
		if (i > 0) json += ",";
		json += "{\"outputFile\":\"" + JsonEscape(p.consolidatedTrack.outputFile) + "\","
			"\"title\":\"" + JsonEscape(p.consolidatedTrack.GetInfo().title) + "\","
			"\"sourceCount\":" + std::to_string(p.sourceTracks.Length()) + ","
			"\"length\":" + std::to_string(p.consolidatedTrack.length) + "}";
	}
	json += "]";
	return env->NewStringUTF(json.c_str());
}

extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeStartSplitConversion(
	JNIEnv *env, jobject,
	jint splitMode, jboolean splitAtTracks, jint partDuration, jint durationUnit, jint durationMode,
	jint numberOfParts, jboolean repeatEnd, jint repeatSeconds,
	jstring jMetadataPattern, jstring jFilenamePattern)
{
	Array<Track> tracks = freac::AndroidJobList::Get()->GetMarkedTracks();
	if (tracks.Length() == 0) return JNI_FALSE;

	freac::SplitterConfig cfg;
	cfg.splitMode       = static_cast<Int>(splitMode);
	cfg.splitAtTracks   = splitAtTracks ? True : False;
	cfg.partDuration    = static_cast<Int>(partDuration);
	cfg.durationUnit    = static_cast<Int>(durationUnit);
	cfg.durationMode    = static_cast<Int>(durationMode);
	cfg.numberOfParts   = static_cast<Int>(numberOfParts);
	cfg.repeatEnd       = repeatEnd ? True : False;
	cfg.repeatSeconds   = static_cast<Int>(repeatSeconds);
	cfg.metadataPattern = FromJString(env, jMetadataPattern);
	cfg.filenamePattern = FromJString(env, jFilenamePattern);
	cfg.SaveToConfig(BoCA::Config::Get());

	return freac::SplitterEngine::ScheduleSplitConversions(tracks, cfg) ? JNI_TRUE : JNI_FALSE;
}

/* -------------------------------------------------------------------------
 * AAudio Player Controls
 * ------------------------------------------------------------------------- */
extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativePlayTrackAt(JNIEnv *, jobject, jint index)
{
	freac::AndroidJobList *jl = freac::AndroidJobList::Get();
	if (index < 0 || index >= jl->GetNOfTracks()) return;
	Track t = jl->GetNthTrack(static_cast<Int>(index));

	std::lock_guard<std::mutex> lock(g_playerMutex);
	if (g_player) g_player->Play(t);
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativePausePlayback(JNIEnv *, jobject)
{
	std::lock_guard<std::mutex> lock(g_playerMutex);
	if (g_player) g_player->Pause();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeResumePlayback(JNIEnv *, jobject)
{
	std::lock_guard<std::mutex> lock(g_playerMutex);
	if (g_player) g_player->Resume();
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeSeekPlayback(JNIEnv *, jobject, jint perMille)
{
	std::lock_guard<std::mutex> lock(g_playerMutex);
	if (g_player) g_player->SetPosition(static_cast<Int>(perMille));
}

extern "C" JNIEXPORT void JNICALL
Java_org_freac_android_core_NativeBridge_nativeStopPlayback(JNIEnv *, jobject)
{
	std::lock_guard<std::mutex> lock(g_playerMutex);
	if (g_player) g_player->Stop();
}

/* -------------------------------------------------------------------------
 * CDDB & Logs / Diagnostics (CpuTopology + BoCA::Protocol)
 * ------------------------------------------------------------------------- */
extern "C" JNIEXPORT jboolean JNICALL
Java_org_freac_android_core_NativeBridge_nativeQueryCDDBForTrack(JNIEnv *, jobject, jint index)
{
	freac::AndroidJobList *jl = freac::AndroidJobList::Get();
	if (index < 0 || index >= jl->GetNOfTracks()) return JNI_FALSE;
	Track t = jl->GetNthTrack(static_cast<Int>(index));
	freac::CDDBInfo info = freac::CDDBService::QueryCDDB(t, False);
	if (info.discID == 0) return JNI_FALSE;

	Info trackInfo = t.GetInfo();
	if (info.dArtist != NIL) trackInfo.artist = info.dArtist;
	if (info.dTitle != NIL)  trackInfo.album  = info.dTitle;
	if (info.dYear > 0)      trackInfo.year   = info.dYear;
	if (info.dGenre != NIL)  trackInfo.genre  = info.dGenre;
	if (t.isCDTrack && t.cdTrack > 0 && t.cdTrack <= info.trackTitles.Length())
	{
		trackInfo.title = info.trackTitles.GetNth(t.cdTrack - 1);
	}
	t.SetInfo(trackInfo);
	BoCA::JobList::Get()->onComponentModifyTrack.Emit(t);
	return JNI_TRUE;
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetProtocolsJson(JNIEnv *env, jobject)
{
	const Array<Protocol *> &protocols = Protocol::Get();
	std::string json = "[";
	for (Int i = 0; i < protocols.Length(); i++)
	{
		Protocol *p = protocols.GetNth(i);
		p->Lock();
		if (i > 0) json += ",";
		json += "{\"name\":\"" + JsonEscape(p->GetName()) + "\",\"lines\":[";
		const Array<String> &msgs = p->GetMessages();
		for (Int m = 0; m < msgs.Length(); m++)
		{
			if (m > 0) json += ",";
			json += "\"" + JsonEscape(msgs.GetNth(m)) + "\"";
		}
		json += "]}";
		p->Release();
	}
	json += "]";
	return env->NewStringUTF(json.c_str());
}

extern "C" JNIEXPORT jstring JNICALL
Java_org_freac_android_core_NativeBridge_nativeGetCpuTopologyJson(JNIEnv *env, jobject)
{
	const freac::AndroidCpuTopology::CoreClusterInfo &info = freac::AndroidCpuTopology::GetTopology();
	std::string json = "{";
	json += "\"onlineCores\":" + std::to_string(info.totalOnlineCores) + ",";
	json += "\"optimalWorkers\":" + std::to_string(freac::AndroidCpuTopology::GetOptimalWorkerCount()) + ",";
	json += "\"heterogeneous\":" + std::string(info.isHeterogeneous ? "true" : "false") + ",";
	json += "\"primeCores\":" + std::to_string(info.primeCores.size()) + ",";
	json += "\"performanceCores\":" + std::to_string(info.performanceCores.size()) + ",";
	json += "\"efficiencyCores\":" + std::to_string(info.efficiencyCores.size());
	json += "}";
	return env->NewStringUTF(json.c_str());
}
