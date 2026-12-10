package org.freac.android.core

import kotlinx.coroutines.CompletableDeferred
import kotlinx.coroutines.flow.MutableSharedFlow
import kotlinx.coroutines.flow.MutableStateFlow
import kotlinx.coroutines.flow.StateFlow
import kotlinx.coroutines.flow.asSharedFlow
import kotlinx.coroutines.flow.asStateFlow
import kotlinx.coroutines.runBlocking
import org.json.JSONArray
import org.json.JSONObject

data class FormatSpec(
    val name: String,
    val lossless: Boolean,
    val extensions: List<String>
)

data class ComponentInfo(
    val id: String,
    val name: String,
    val version: String,
    val type: Int,
    val formats: List<FormatSpec>
) {
    companion object {
        // Must mirror BoCA::AS::ComponentType in boca/include/boca/application/componentspecs.h
        const val TYPE_DECODER = 1
        const val TYPE_ENCODER = 2
        const val TYPE_TAGGER = 3
        const val TYPE_EXTENSION = 4
        const val TYPE_DSP = 5
        const val TYPE_OUTPUT = 6
        const val TYPE_DEVICEINFO = 7
        const val TYPE_PLAYLIST = 8
        const val TYPE_VERIFIER = 9
        const val TYPE_MUXER = 10
    }
}

data class TrackItem(
    val trackId: Int,
    val marked: Boolean,
    val fileName: String,
    val outputFile: String,
    val decoderId: String,
    val artist: String,
    val title: String,
    val album: String,
    val albumArtist: String,
    val genre: String,
    val comment: String,
    val year: Int,
    val track: Int,
    val numTracks: Int,
    val disc: Int,
    val numDiscs: Int,
    val length: Long,
    val approxLength: Long,
    val fileSize: Long,
    val isCDTrack: Boolean,
    val drive: Int,
    val cdTrack: Int,
    val discId: Long,
    val lossless: Boolean,
    val hasCoverArt: Boolean,
    val rate: Int,
    val bits: Int,
    val channels: Int,
    val floatFormat: Boolean,
    val trackGain: String,
    val albumGain: String
)

data class ConversionProgressState(
    val isConverting: Boolean = false,
    val isPaused: Boolean = false,
    val currentTrackId: Int = -1,
    val currentTrackLabel: String = "",
    val decoderName: String = "",
    val encoderName: String = "",
    val step: Int = -1,
    val trackProgressPerMille: Int = 0,
    val trackSecondsLeft: Int = 0,
    val totalProgressPerMille: Int = 0,
    val totalSecondsLeft: Int = 0
)

data class PlayerState(
    val trackId: Int = -1,
    val isPlaying: Boolean = false,
    val isPaused: Boolean = false,
    val progressPerMille: Int = 0
)

data class CpuTopologyInfo(
    val onlineCores: Int = 1,
    val optimalWorkers: Int = 1,
    val heterogeneous: Boolean = false,
    val primeCores: Int = 0,
    val performanceCores: Int = 0,
    val efficiencyCores: Int = 0
)

data class ProtocolLog(
    val name: String,
    val lines: List<String>
)

data class SplitPartPreview(
    val outputFile: String,
    val title: String,
    val sourceCount: Int,
    val length: Long
)

data class CDDBMatchItem(
    val category: String,
    val title: String,
    val discId: Long
)

sealed class HostPromptRequest {
    abstract val id: Long

    data class LossyToLossless(
        override val id: Long,
        val message: String,
        val result: CompletableDeferred<Int>
    ) : HostPromptRequest()

    data class OverwriteSingle(
        override val id: Long,
        val outputFile: String,
        val result: CompletableDeferred<Int>
    ) : HostPromptRequest()

    data class OverwriteBatch(
        override val id: Long,
        val existingFiles: List<String>,
        val result: CompletableDeferred<IntArray>
    ) : HostPromptRequest()

    data class SelectSingleFormat(
        override val id: Long,
        val formatsJson: String,
        val result: CompletableDeferred<Int>
    ) : HostPromptRequest()

    data class RequestSingleOutputFile(
        override val id: Long,
        val defaultFileName: String,
        val result: CompletableDeferred<String>
    ) : HostPromptRequest()

    data class SelectCDDBMatch(
        override val id: Long,
        val matches: List<CDDBMatchItem>,
        val fuzzy: Boolean,
        val result: CompletableDeferred<Int>
    ) : HostPromptRequest()
}

data class JobStatusInfo(
    val handle: Int,
    val text: String,
    val progressPerMille: Int,
    val secondsLeft: Int
)

object NativeBridge {
    init {
        System.loadLibrary("smooth-0.9")
        System.loadLibrary("boca-1.0")
        System.loadLibrary("freac_jni")
    }

    private val _tracks = MutableStateFlow<List<TrackItem>>(emptyList())
    val tracks: StateFlow<List<TrackItem>> = _tracks.asStateFlow()

    private val _components = MutableStateFlow<List<ComponentInfo>>(emptyList())
    val components: StateFlow<List<ComponentInfo>> = _components.asStateFlow()

    private val _conversion = MutableStateFlow(ConversionProgressState())
    val conversion: StateFlow<ConversionProgressState> = _conversion.asStateFlow()

    private val _player = MutableStateFlow(PlayerState())
    val player: StateFlow<PlayerState> = _player.asStateFlow()

    private val _jobStatus = MutableStateFlow<JobStatusInfo?>(null)
    val jobStatus: StateFlow<JobStatusInfo?> = _jobStatus.asStateFlow()

    private val _activePrompt = MutableStateFlow<HostPromptRequest?>(null)
    val activePrompt: StateFlow<HostPromptRequest?> = _activePrompt.asStateFlow()

    private val _messages = MutableSharedFlow<Pair<Int, String>>(extraBufferCapacity = 32)
    val messages = _messages.asSharedFlow()

    private val _jobErrors = MutableSharedFlow<Pair<List<String>, List<String>>>(extraBufferCapacity = 8)
    val jobErrors = _jobErrors.asSharedFlow()

    @Volatile
    private var initialized = false
    private var promptSeq = 1L

    fun initEngineIfNeeded(
        appDir: String,
        dataDir: String,
        cacheDir: String,
        resDir: String,
        tempDir: String,
        defaultOutDir: String
    ) {
        if (initialized) return
        synchronized(this) {
            if (initialized) return
            nativeInitEngine(appDir, dataDir, cacheDir, resDir, tempDir, defaultOutDir)
            initialized = true
            refreshComponents()
            refreshJoblist()
        }
    }

    fun shutdownEngine() {
        synchronized(this) {
            if (!initialized) return
            nativeShutdownEngine()
            initialized = false
        }
    }

    fun refreshJoblist() {
        if (!initialized) return
        val json = nativeGetJoblistJson()
        val arr = JSONArray(json)
        val list = ArrayList<TrackItem>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.getJSONObject(i)
            list.add(
                TrackItem(
                    trackId = o.optInt("trackId"),
                    marked = o.optBoolean("marked", true),
                    fileName = o.optString("fileName"),
                    outputFile = o.optString("outputFile"),
                    decoderId = o.optString("decoderId"),
                    artist = o.optString("artist"),
                    title = o.optString("title"),
                    album = o.optString("album"),
                    albumArtist = o.optString("albumArtist"),
                    genre = o.optString("genre"),
                    comment = o.optString("comment"),
                    year = o.optInt("year", -1),
                    track = o.optInt("track", -1),
                    numTracks = o.optInt("numTracks", -1),
                    disc = o.optInt("disc", 0),
                    numDiscs = o.optInt("numDiscs", 0),
                    length = o.optLong("length", -1L),
                    approxLength = o.optLong("approxLength", -1L),
                    fileSize = o.optLong("fileSize", -1L),
                    isCDTrack = o.optBoolean("isCDTrack", false),
                    drive = o.optInt("drive", 0),
                    cdTrack = o.optInt("cdTrack", 0),
                    discId = o.optLong("discId", 0L),
                    lossless = o.optBoolean("lossless", false),
                    hasCoverArt = o.optBoolean("hasCoverArt", false),
                    rate = o.optInt("rate", 44100),
                    bits = o.optInt("bits", 16),
                    channels = o.optInt("channels", 2),
                    floatFormat = o.optBoolean("floatFormat", false),
                    trackGain = o.optString("trackGain"),
                    albumGain = o.optString("albumGain")
                )
            )
        }
        _tracks.value = list
    }

    fun refreshComponents() {
        if (!initialized) return
        val arr = JSONArray(nativeGetComponentsJson())
        val list = ArrayList<ComponentInfo>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.getJSONObject(i)
            val fArr = o.optJSONArray("formats") ?: JSONArray()
            val formats = ArrayList<FormatSpec>(fArr.length())
            for (f in 0 until fArr.length()) {
                val fo = fArr.getJSONObject(f)
                val eArr = fo.optJSONArray("extensions") ?: JSONArray()
                val exts = ArrayList<String>(eArr.length())
                for (e in 0 until eArr.length()) exts.add(eArr.getString(e))
                formats.add(FormatSpec(fo.optString("name"), fo.optBoolean("lossless"), exts))
            }
            list.add(
                ComponentInfo(
                    id = o.optString("id"),
                    name = o.optString("name"),
                    version = o.optString("version"),
                    type = o.optInt("type"),
                    formats = formats
                )
            )
        }
        _components.value = list
    }

    fun reloadExternalComponents() {
        if (!initialized) return
        nativeReloadExternalComponents()
        refreshComponents()
    }

    fun getCpuTopology(): CpuTopologyInfo {
        if (!initialized) return CpuTopologyInfo()
        val o = JSONObject(nativeGetCpuTopologyJson())
        return CpuTopologyInfo(
            onlineCores = o.optInt("onlineCores", 1),
            optimalWorkers = o.optInt("optimalWorkers", 1),
            heterogeneous = o.optBoolean("heterogeneous", false),
            primeCores = o.optInt("primeCores", 0),
            performanceCores = o.optInt("performanceCores", 0),
            efficiencyCores = o.optInt("efficiencyCores", 0)
        )
    }

    fun getProtocols(): List<ProtocolLog> {
        if (!initialized) return emptyList()
        val arr = JSONArray(nativeGetProtocolsJson())
        val list = ArrayList<ProtocolLog>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.getJSONObject(i)
            val linesArr = o.optJSONArray("lines") ?: JSONArray()
            val lines = ArrayList<String>(linesArr.length())
            for (m in 0 until linesArr.length()) lines.add(linesArr.getString(m))
            list.add(ProtocolLog(o.optString("name"), lines))
        }
        return list
    }

    fun previewSplitParts(
        splitMode: Int,
        splitAtTracks: Boolean,
        partDuration: Int,
        durationUnit: Int,
        durationMode: Int,
        numberOfParts: Int,
        repeatEnd: Boolean,
        repeatSeconds: Int,
        metadataPattern: String,
        filenamePattern: String
    ): List<SplitPartPreview> {
        if (!initialized) return emptyList()
        val arr = JSONArray(
            nativePreviewSplitPartsJson(
                splitMode, splitAtTracks, partDuration, durationUnit, durationMode,
                numberOfParts, repeatEnd, repeatSeconds, metadataPattern, filenamePattern
            )
        )
        val list = ArrayList<SplitPartPreview>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.getJSONObject(i)
            list.add(
                SplitPartPreview(
                    outputFile = o.optString("outputFile"),
                    title = o.optString("title"),
                    sourceCount = o.optInt("sourceCount"),
                    length = o.optLong("length")
                )
            )
        }
        return list
    }

    fun clearPrompt() {
        _activePrompt.value = null
    }

    // Native JNI declarations
    external fun nativeInitEngine(
        appDir: String,
        dataDir: String,
        cacheDir: String,
        resDir: String,
        tempDir: String,
        defaultOutDir: String
    )
    external fun nativeShutdownEngine()
    external fun nativeReloadExternalComponents()

    external fun nativeGetComponentsJson(): String
    external fun nativeGetConfigInt(category: String, key: String, defaultVal: Int): Int
    external fun nativeSetConfigInt(category: String, key: String, value: Int)
    external fun nativeGetConfigString(category: String, key: String, defaultVal: String): String
    external fun nativeSetConfigString(category: String, key: String, value: String)
    external fun nativeSaveConfig(): Boolean

    external fun nativeGetConfigProfilesJson(): String
    external fun nativeSetActiveConfigProfile(name: String): Boolean
    external fun nativeAddConfigProfile(name: String): Boolean
    external fun nativeRemoveConfigProfile(name: String): Boolean

    external fun nativeAddFiles(uris: Array<String>): Boolean
    external fun nativeAddByPattern(dir: String, pattern: String, recursive: Boolean)
    external fun nativeGetJoblistJson(): String
    external fun nativeSetTrackMarked(index: Int, marked: Boolean)
    external fun nativeRemoveTrackAt(index: Int)
    external fun nativeRemoveAllTracks()
    external fun nativeSelectAll()
    external fun nativeSelectNone()
    external fun nativeToggleSelection()
    external fun nativeSavePlaylist(file: String): Boolean
    external fun nativeUpdateTrackTags(
        index: Int,
        artist: String,
        title: String,
        album: String,
        albumArtist: String,
        genre: String,
        comment: String,
        year: Int,
        trackNum: Int,
        numTracks: Int,
        disc: Int,
        numDiscs: Int
    ): Boolean
    external fun nativeGetTrackCoverArt(index: Int): ByteArray?

    external fun nativeStartConversion(): Boolean
    external fun nativePauseConversion()
    external fun nativeResumeConversion()
    external fun nativeSkipTrackConversion()
    external fun nativeStopConversion()
    external fun nativeIsConverting(): Boolean
    external fun nativeIsConversionPaused(): Boolean

    external fun nativePreviewSplitPartsJson(
        splitMode: Int,
        splitAtTracks: Boolean,
        partDuration: Int,
        durationUnit: Int,
        durationMode: Int,
        numberOfParts: Int,
        repeatEnd: Boolean,
        repeatSeconds: Int,
        metadataPattern: String,
        filenamePattern: String
    ): String

    external fun nativeStartSplitConversion(
        splitMode: Int,
        splitAtTracks: Boolean,
        partDuration: Int,
        durationUnit: Int,
        durationMode: Int,
        numberOfParts: Int,
        repeatEnd: Boolean,
        repeatSeconds: Int,
        metadataPattern: String,
        filenamePattern: String
    ): Boolean

    external fun nativePlayTrackAt(index: Int)
    external fun nativePausePlayback()
    external fun nativeResumePlayback()
    external fun nativeSeekPlayback(perMille: Int)
    external fun nativeStopPlayback()

    external fun nativeQueryCDDBForTrack(index: Int): Boolean
    external fun nativeGetProtocolsJson(): String
    external fun nativeGetCpuTopologyJson(): String

    // Callbacks invoked from C++ threads
    @Suppress("unused")
    fun onJobStatus(handle: Int, text: String, progressPerMille: Int, secondsLeft: Int) {
        _jobStatus.value = if (progressPerMille >= 1000 && secondsLeft == 0) {
            null
        } else {
            JobStatusInfo(handle, text, progressPerMille, secondsLeft)
        }
    }

    @Suppress("unused")
    fun onJobErrors(errors: Array<String>, warnings: Array<String>) {
        _jobErrors.tryEmit(errors.toList() to warnings.toList())
    }

    @Suppress("unused")
    fun onMessage(kind: Int, text: String) {
        _messages.tryEmit(kind to text)
    }

    @Suppress("unused")
    fun onStartEncoding() {
        _conversion.value = ConversionProgressState(isConverting = true)
    }

    @Suppress("unused")
    fun onFinishEncoding(cancelled: Boolean) {
        _conversion.value = ConversionProgressState(isConverting = false)
        refreshJoblist()
    }

    @Suppress("unused")
    fun onEncodeTrack(trackId: Int, trackLabel: String, decoderName: String, encoderName: String, step: Int) {
        _conversion.value = _conversion.value.copy(
            isConverting = true,
            currentTrackId = trackId,
            currentTrackLabel = trackLabel,
            decoderName = decoderName,
            encoderName = encoderName,
            step = step
        )
    }

    @Suppress("unused")
    fun onConversionProgress(trackProg: Int, trackSec: Int, totalProg: Int, totalSec: Int) {
        _conversion.value = _conversion.value.copy(
            isConverting = true,
            isPaused = nativeIsConversionPaused(),
            trackProgressPerMille = trackProg,
            trackSecondsLeft = trackSec,
            totalProgressPerMille = totalProg,
            totalSecondsLeft = totalSec
        )
    }

    @Suppress("unused")
    fun onJoblistChanged() {
        refreshJoblist()
    }

    @Suppress("unused")
    fun onPlayerState(trackId: Int, playing: Boolean, paused: Boolean) {
        _player.value = _player.value.copy(trackId = trackId, isPlaying = playing, isPaused = paused)
    }

    @Suppress("unused")
    fun onPlayerProgress(perMille: Int) {
        _player.value = _player.value.copy(progressPerMille = perMille)
    }

    @Suppress("unused")
    fun onConfirmLossyToLossless(message: String): Int {
        val deferred = CompletableDeferred<Int>()
        _activePrompt.value = HostPromptRequest.LossyToLossless(promptSeq++, message, deferred)
        return runBlocking { deferred.await() }
    }

    @Suppress("unused")
    fun onConfirmOverwriteSingle(outputFile: String): Int {
        val deferred = CompletableDeferred<Int>()
        _activePrompt.value = HostPromptRequest.OverwriteSingle(promptSeq++, outputFile, deferred)
        return runBlocking { deferred.await() }
    }

    @Suppress("unused")
    fun onConfirmOverwriteBatch(files: Array<String>): IntArray {
        val deferred = CompletableDeferred<IntArray>()
        _activePrompt.value = HostPromptRequest.OverwriteBatch(promptSeq++, files.toList(), deferred)
        return runBlocking { deferred.await() }
    }

    @Suppress("unused")
    fun onSelectSingleFileFormat(formatsJson: String): Int {
        val deferred = CompletableDeferred<Int>()
        _activePrompt.value = HostPromptRequest.SelectSingleFormat(promptSeq++, formatsJson, deferred)
        return runBlocking { deferred.await() }
    }

    @Suppress("unused")
    fun onRequestSingleOutputFile(defaultFileName: String): String {
        val deferred = CompletableDeferred<String>()
        _activePrompt.value = HostPromptRequest.RequestSingleOutputFile(promptSeq++, defaultFileName, deferred)
        return runBlocking { deferred.await() }
    }

    @Suppress("unused")
    fun onCDDBError(queryString: String, errorText: String) {
        _messages.tryEmit(2 to "CDDB ($queryString): $errorText")
    }

    @Suppress("unused")
    fun onCDDBMultiMatch(matchesJson: String, fuzzy: Boolean): Int {
        val arr = JSONArray(matchesJson)
        val matches = ArrayList<CDDBMatchItem>(arr.length())
        for (i in 0 until arr.length()) {
            val o = arr.getJSONObject(i)
            matches.add(CDDBMatchItem(o.optString("category"), o.optString("title"), o.optLong("discId")))
        }
        val deferred = CompletableDeferred<Int>()
        _activePrompt.value = HostPromptRequest.SelectCDDBMatch(promptSeq++, matches, fuzzy, deferred)
        return runBlocking { deferred.await() }
    }
}
