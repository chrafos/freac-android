package org.freac.android.ui

import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.items
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.Checkbox
import androidx.compose.material3.DropdownMenuItem
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.ExposedDropdownMenuBox
import androidx.compose.material3.ExposedDropdownMenuDefaults
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.MenuAnchorType
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.RadioButton
import androidx.compose.material3.Slider
import androidx.compose.material3.Switch
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.material3.VerticalDivider
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.unit.dp
import org.freac.android.core.ComponentInfo
import org.freac.android.core.NativeBridge
import org.freac.android.core.SafAndModuleHelper
import org.freac.android.core.SplitPartPreview
import org.freac.android.service.ConversionService
import kotlin.math.roundToInt

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun EncoderDspScreen(
    components: List<ComponentInfo>,
    selectedEncoderId: String,
    isWide: Boolean = false,
    onSelectEncoder: (String) -> Unit
) {
    val encoders = remember(components) { components.filter { it.type == ComponentInfo.TYPE_ENCODER } }
    val dsps = remember(components) { components.filter { it.type == ComponentInfo.TYPE_DSP } }

    var encoderExpanded by remember { mutableStateOf(false) }
    var outputDir by remember {
        mutableStateOf(NativeBridge.nativeGetConfigString("Settings", "EncoderOutputDirectory", ""))
    }
    var filenamePattern by remember {
        mutableStateOf(NativeBridge.nativeGetConfigString("Settings", "EncoderFilenamePattern", "<albumartist> - <album>\\<track> - <title>"))
    }
    var singleFile by remember {
        mutableStateOf(NativeBridge.nativeGetConfigInt("Settings", "EncodeToSingleFile", 0) != 0)
    }
    var onTheFly by remember {
        mutableStateOf(NativeBridge.nativeGetConfigInt("Settings", "EncodeOnTheFly", 1) != 0)
    }
    var activeDsps by remember {
        mutableStateOf(
            NativeBridge.nativeGetConfigString("Processing", "Components", "")
                .split(',').map { it.trim() }.filter { it.isNotEmpty() }.toSet()
        )
    }
    var enableProcessing by remember {
        mutableStateOf(NativeBridge.nativeGetConfigInt("Processing", "EnableProcessing", 0) != 0)
    }

    var flacCompression by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("FLAC", "CompressionLevel", 5)) }
    var lameQuality by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("LAME", "VBRQuality", 2)) }
    var opusBitrate by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("Opus", "Bitrate", 128)) }
    var vorbisQuality by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("Vorbis", "Quality", 60)) }
    var fdkBitrate by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("FDKAAC", "Bitrate", 192)) }

    @Composable
    fun EncoderPane(modifier: Modifier) {
        Column(modifier = modifier, verticalArrangement = Arrangement.spacedBy(10.dp)) {
            Text("Encoder & Output", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)

            ExposedDropdownMenuBox(expanded = encoderExpanded, onExpandedChange = { encoderExpanded = it }) {
                val activeEnc = encoders.firstOrNull { it.id == selectedEncoderId }
                OutlinedTextField(
                    value = activeEnc?.name ?: selectedEncoderId,
                    onValueChange = {},
                    readOnly = true,
                    label = { Text("Active Encoder") },
                    trailingIcon = { ExposedDropdownMenuDefaults.TrailingIcon(expanded = encoderExpanded) },
                    modifier = Modifier.menuAnchor(MenuAnchorType.PrimaryNotEditable).fillMaxWidth()
                )
                ExposedDropdownMenu(expanded = encoderExpanded, onDismissRequest = { encoderExpanded = false }) {
                    encoders.forEach { enc ->
                        DropdownMenuItem(
                            text = { Text("${enc.name} (${enc.id})") },
                            onClick = {
                                onSelectEncoder(enc.id)
                                encoderExpanded = false
                            }
                        )
                    }
                }
            }

            when {
                selectedEncoderId.contains("flac", ignoreCase = true) -> {
                    Text("FLAC Compression Level: $flacCompression")
                    Slider(
                        value = flacCompression.toFloat(),
                        onValueChange = {
                            flacCompression = it.roundToInt()
                            NativeBridge.nativeSetConfigInt("FLAC", "CompressionLevel", flacCompression)
                        },
                        valueRange = 0f..8f,
                        steps = 7
                    )
                }
                selectedEncoderId.contains("lame", ignoreCase = true) -> {
                    Text("LAME VBR Quality: V$lameQuality")
                    Slider(
                        value = lameQuality.toFloat(),
                        onValueChange = {
                            lameQuality = it.roundToInt()
                            NativeBridge.nativeSetConfigInt("LAME", "VBRQuality", lameQuality)
                        },
                        valueRange = 0f..9f,
                        steps = 8
                    )
                }
                selectedEncoderId.contains("opus", ignoreCase = true) -> {
                    Text("Opus Bitrate: $opusBitrate kbps")
                    Slider(
                        value = opusBitrate.toFloat(),
                        onValueChange = {
                            opusBitrate = it.roundToInt()
                            NativeBridge.nativeSetConfigInt("Opus", "Bitrate", opusBitrate)
                        },
                        valueRange = 32f..320f
                    )
                }
                selectedEncoderId.contains("vorbis", ignoreCase = true) -> {
                    Text("Ogg Vorbis Quality: ${vorbisQuality / 10.0}")
                    Slider(
                        value = vorbisQuality.toFloat(),
                        onValueChange = {
                            vorbisQuality = it.roundToInt()
                            NativeBridge.nativeSetConfigInt("Vorbis", "Quality", vorbisQuality)
                        },
                        valueRange = -10f..100f
                    )
                }
                selectedEncoderId.contains("fdkaac", ignoreCase = true) -> {
                    Text("FDK-AAC Bitrate: $fdkBitrate kbps")
                    Slider(
                        value = fdkBitrate.toFloat(),
                        onValueChange = {
                            fdkBitrate = it.roundToInt()
                            NativeBridge.nativeSetConfigInt("FDKAAC", "Bitrate", fdkBitrate)
                        },
                        valueRange = 64f..320f
                    )
                }
            }

            OutlinedTextField(
                value = outputDir,
                onValueChange = {
                    outputDir = it
                    NativeBridge.nativeSetConfigString("Settings", "EncoderOutputDirectory", it)
                },
                label = { Text("Output Directory") },
                modifier = Modifier.fillMaxWidth(),
                singleLine = true
            )

            OutlinedTextField(
                value = filenamePattern,
                onValueChange = {
                    filenamePattern = it
                    NativeBridge.nativeSetConfigString("Settings", "EncoderFilenamePattern", it)
                },
                label = { Text("Filename Pattern") },
                modifier = Modifier.fillMaxWidth(),
                singleLine = true
            )

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Encode on-the-fly", modifier = Modifier.weight(1f))
                Switch(checked = onTheFly, onCheckedChange = {
                    onTheFly = it
                    NativeBridge.nativeSetConfigInt("Settings", "EncodeOnTheFly", if (it) 1 else 0)
                })
            }

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Encode to single output file", modifier = Modifier.weight(1f))
                Switch(checked = singleFile, onCheckedChange = {
                    singleFile = it
                    NativeBridge.nativeSetConfigInt("Settings", "EncodeToSingleFile", if (it) 1 else 0)
                })
            }
        }
    }

    @Composable
    fun DspPane(modifier: Modifier) {
        Column(modifier = modifier, verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("DSP Chain (${activeDsps.size} active)", style = MaterialTheme.typography.titleMedium, modifier = Modifier.weight(1f))
                Switch(checked = enableProcessing, onCheckedChange = {
                    enableProcessing = it
                    NativeBridge.nativeSetConfigInt("Processing", "EnableProcessing", if (it) 1 else 0)
                })
            }

            dsps.forEach { dsp ->
                Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                    Checkbox(
                        checked = dsp.id in activeDsps,
                        onCheckedChange = { checked ->
                            val next = activeDsps.toMutableSet()
                            if (checked) next.add(dsp.id) else next.remove(dsp.id)
                            activeDsps = next
                            NativeBridge.nativeSetConfigString("Processing", "Components", next.joinToString(","))
                        }
                    )
                    Column {
                        Text(dsp.name)
                        Text(dsp.id, style = MaterialTheme.typography.labelSmall)
                    }
                }
            }

            Button(onClick = { NativeBridge.nativeSaveConfig() }, modifier = Modifier.fillMaxWidth()) {
                Text("Save Encoder & DSP Settings")
            }
        }
    }

    if (isWide) {
        Row(modifier = Modifier.fillMaxSize().padding(12.dp), horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            EncoderPane(Modifier.weight(1f).fillMaxHeight().verticalScroll(rememberScrollState()))
            VerticalDivider()
            DspPane(Modifier.weight(1f).fillMaxHeight().verticalScroll(rememberScrollState()))
        }
    } else {
        Column(
            modifier = Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(12.dp),
            verticalArrangement = Arrangement.spacedBy(12.dp)
        ) {
            EncoderPane(Modifier.fillMaxWidth())
            HorizontalDivider()
            DspPane(Modifier.fillMaxWidth())
        }
    }
}

@Composable
fun SplitterScreen(isWide: Boolean = false) {
    val context = LocalContext.current
    var splitMode by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("Splitter", "SplitMode", 0)) }
    var splitAtTracks by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Splitter", "SplitAtTracks", 1) != 0) }
    var partDuration by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Splitter", "PartDuration", 15).toString()) }
    var durationUnit by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("Splitter", "DurationUnit", 1)) }
    var numberOfParts by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Splitter", "NumberOfParts", 2).toString()) }
    var repeatEnd by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Splitter", "RepeatEnd", 0) != 0) }
    var repeatSeconds by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Splitter", "RepeatSeconds", 5).toString()) }
    var metadataPattern by remember { mutableStateOf(NativeBridge.nativeGetConfigString("Splitter", "MetadataString", "<albumartist> - <album>")) }
    var filenamePattern by remember { mutableStateOf(NativeBridge.nativeGetConfigString("Splitter", "FileNamePattern", "<albumartist> - <album> - <track>")) }
    var previews by remember { mutableStateOf<List<SplitPartPreview>>(emptyList()) }

    @Composable
    fun ControlsPane(modifier: Modifier) {
        Column(modifier = modifier, verticalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("Batch File Splitter", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)

            Row(
                modifier = Modifier.horizontalScroll(rememberScrollState()),
                horizontalArrangement = Arrangement.spacedBy(10.dp)
            ) {
                listOf("By Duration", "Fixed Parts", "By Metadata").forEachIndexed { idx, label ->
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        RadioButton(selected = splitMode == idx, onClick = { splitMode = idx })
                        Text(label)
                    }
                }
            }

            if (splitMode == 0) {
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp), verticalAlignment = Alignment.CenterVertically) {
                    OutlinedTextField(
                        value = partDuration,
                        onValueChange = { partDuration = it },
                        label = { Text("Duration") },
                        modifier = Modifier.weight(1f),
                        singleLine = true
                    )
                    OutlinedButton(onClick = { durationUnit = (durationUnit + 1) % 3 }) {
                        Text(when (durationUnit) { 0 -> "Seconds"; 1 -> "Minutes"; else -> "Hours" })
                    }
                }
            } else if (splitMode == 1) {
                OutlinedTextField(
                    value = numberOfParts,
                    onValueChange = { numberOfParts = it },
                    label = { Text("Number of parts") },
                    modifier = Modifier.fillMaxWidth(),
                    singleLine = true
                )
            } else {
                OutlinedTextField(
                    value = metadataPattern,
                    onValueChange = { metadataPattern = it },
                    label = { Text("Split metadata pattern") },
                    modifier = Modifier.fillMaxWidth(),
                    singleLine = true
                )
            }

            OutlinedTextField(
                value = filenamePattern,
                onValueChange = { filenamePattern = it },
                label = { Text("Output filename pattern") },
                modifier = Modifier.fillMaxWidth(),
                singleLine = true
            )

            Row(verticalAlignment = Alignment.CenterVertically) {
                Checkbox(checked = splitAtTracks, onCheckedChange = { splitAtTracks = it })
                Text("Split only at track boundaries")
            }

            Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Checkbox(checked = repeatEnd, onCheckedChange = { repeatEnd = it })
                Text("Repeat end (sec):")
                OutlinedTextField(
                    value = repeatSeconds,
                    onValueChange = { repeatSeconds = it },
                    modifier = Modifier.weight(1f),
                    enabled = repeatEnd,
                    singleLine = true
                )
            }

            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                OutlinedButton(
                    onClick = {
                        previews = NativeBridge.previewSplitParts(
                            splitMode, splitAtTracks, partDuration.toIntOrNull() ?: 15,
                            durationUnit, 1, numberOfParts.toIntOrNull() ?: 2,
                            repeatEnd, repeatSeconds.toIntOrNull() ?: 5, metadataPattern, filenamePattern
                        )
                    },
                    modifier = Modifier.weight(1f)
                ) { Text("Preview Parts") }

                Button(
                    onClick = {
                        val ok = NativeBridge.nativeStartSplitConversion(
                            splitMode, splitAtTracks, partDuration.toIntOrNull() ?: 15,
                            durationUnit, 1, numberOfParts.toIntOrNull() ?: 2,
                            repeatEnd, repeatSeconds.toIntOrNull() ?: 5, metadataPattern, filenamePattern
                        )
                        if (ok) ConversionService.startConversion(context)
                    },
                    modifier = Modifier.weight(1f)
                ) { Text("Start Split") }
            }
        }
    }

    @Composable
    fun PreviewPane(modifier: Modifier) {
        Column(modifier = modifier) {
            Text("Split Preview (${previews.size} parts)", style = MaterialTheme.typography.titleSmall, fontWeight = FontWeight.SemiBold)
            Spacer(Modifier.height(6.dp))
            LazyColumn(modifier = Modifier.fillMaxSize()) {
                items(previews) { part ->
                    Card(modifier = Modifier.fillMaxWidth().padding(vertical = 3.dp)) {
                        Column(modifier = Modifier.padding(8.dp)) {
                            Text(part.title.ifBlank { part.outputFile }, fontWeight = FontWeight.Medium)
                            Text("${part.sourceCount} tracks -> ${part.outputFile}", style = MaterialTheme.typography.bodySmall)
                        }
                    }
                }
            }
        }
    }

    if (isWide) {
        Row(modifier = Modifier.fillMaxSize().padding(12.dp), horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            ControlsPane(Modifier.weight(1f).fillMaxHeight().verticalScroll(rememberScrollState()))
            VerticalDivider()
            PreviewPane(Modifier.weight(1f).fillMaxHeight())
        }
    } else {
        Column(modifier = Modifier.fillMaxSize().padding(12.dp), verticalArrangement = Arrangement.spacedBy(8.dp)) {
            ControlsPane(Modifier.fillMaxWidth())
            PreviewPane(Modifier.weight(1f).fillMaxWidth())
        }
    }
}

@Composable
fun SettingsModulesScreen(
    zeroAnimation: Boolean,
    isWide: Boolean = false,
    onToggleZeroAnimation: (Boolean) -> Unit,
    onInstallPackClick: () -> Unit
) {
    val context = LocalContext.current
    var installedLibs by remember { mutableStateOf(SafAndModuleHelper.listInstalledPackLibs(context)) }
    val topology = remember { NativeBridge.getCpuTopology() }
    var protocols by remember { mutableStateOf(NativeBridge.getProtocols()) }

    var parallelEnabled by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Resources", "EnableParallelConversions", 1) != 0) }
    var superFast by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Resources", "EnableSuperFastMode", 1) != 0) }
    var bgEfficiency by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Android", "BackgroundEfficiencyOnly", 0) != 0) }
    var threadCount by remember { mutableIntStateOf(NativeBridge.nativeGetConfigInt("Resources", "NumberOfConversionThreads", 0)) }
    var verifyOutput by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("Verification", "VerifyOutput", 0) != 0) }
    var cddbEnabled by remember { mutableStateOf(NativeBridge.nativeGetConfigInt("freedb", "EnableRemote", 1) != 0) }

    @Composable
    fun SettingsPane(modifier: Modifier) {
        Column(modifier = modifier, verticalArrangement = Arrangement.spacedBy(10.dp)) {
            Text("UI & Performance", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Zero-Animation Mode (snappy UI)", modifier = Modifier.weight(1f))
                Switch(checked = zeroAnimation, onCheckedChange = onToggleZeroAnimation)
            }

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Parallel Conversions", modifier = Modifier.weight(1f))
                Switch(checked = parallelEnabled, onCheckedChange = {
                    parallelEnabled = it
                    NativeBridge.nativeSetConfigInt("Resources", "EnableParallelConversions", if (it) 1 else 0)
                })
            }

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("SuperFast Single-File Mode", modifier = Modifier.weight(1f))
                Switch(checked = superFast, onCheckedChange = {
                    superFast = it
                    NativeBridge.nativeSetConfigInt("Resources", "EnableSuperFastMode", if (it) 1 else 0)
                })
            }

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Pin Background Jobs to E-Cores", modifier = Modifier.weight(1f))
                Switch(checked = bgEfficiency, onCheckedChange = {
                    bgEfficiency = it
                    NativeBridge.nativeSetConfigInt("Android", "BackgroundEfficiencyOnly", if (it) 1 else 0)
                })
            }

            Text("Worker Threads: ${if (threadCount == 0) "Auto (${topology.optimalWorkers})" else threadCount}")
            Slider(
                value = threadCount.toFloat(),
                onValueChange = {
                    threadCount = it.roundToInt()
                    NativeBridge.nativeSetConfigInt("Resources", "NumberOfConversionThreads", threadCount)
                },
                valueRange = 0f..topology.onlineCores.coerceAtLeast(1).toFloat(),
                steps = (topology.onlineCores - 1).coerceAtLeast(0)
            )

            Card(modifier = Modifier.fillMaxWidth()) {
                Column(modifier = Modifier.padding(10.dp)) {
                    Text("ARM64 SoC Topology", fontWeight = FontWeight.SemiBold)
                    Text(
                        "Online: ${topology.onlineCores} | Prime: ${topology.primeCores} | Perf: ${topology.performanceCores} | Eff: ${topology.efficiencyCores} | Optimal workers: ${topology.optimalWorkers}",
                        style = MaterialTheme.typography.bodySmall
                    )
                }
            }

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Verify Output (MD5 / Lossless)", modifier = Modifier.weight(1f))
                Switch(checked = verifyOutput, onCheckedChange = {
                    verifyOutput = it
                    NativeBridge.nativeSetConfigInt("Verification", "VerifyOutput", if (it) 1 else 0)
                })
            }

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Remote CDDB / freedb Lookup", modifier = Modifier.weight(1f))
                Switch(checked = cddbEnabled, onCheckedChange = {
                    cddbEnabled = it
                    NativeBridge.nativeSetConfigInt("freedb", "EnableRemote", if (it) 1 else 0)
                })
            }

            Button(onClick = { NativeBridge.nativeSaveConfig() }, modifier = Modifier.fillMaxWidth()) {
                Text("Save Settings")
            }
        }
    }

    @Composable
    fun ModulesAndLogsPane(modifier: Modifier) {
        Column(modifier = modifier, verticalArrangement = Arrangement.spacedBy(10.dp)) {
            Text("Optional Module Packs", style = MaterialTheme.typography.titleMedium, fontWeight = FontWeight.SemiBold)
            Text(
                "Install local pack .zip (ai-denoise, extra-codecs, cd-ripper) into app storage without restarting.",
                style = MaterialTheme.typography.bodySmall
            )
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                Button(onClick = onInstallPackClick) { Text("Install Pack (.zip)") }
                OutlinedButton(onClick = {
                    NativeBridge.reloadExternalComponents()
                    installedLibs = SafAndModuleHelper.listInstalledPackLibs(context)
                }) { Text("Reload Plugins") }
            }

            installedLibs.forEach { rel ->
                Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                    Text(rel, modifier = Modifier.weight(1f), style = MaterialTheme.typography.bodySmall)
                    TextButton(onClick = {
                        SafAndModuleHelper.removeInstalledPackLib(context, rel)
                        installedLibs = SafAndModuleHelper.listInstalledPackLibs(context)
                    }) { Text("Remove") }
                }
            }

            HorizontalDivider()

            Row(verticalAlignment = Alignment.CenterVertically, modifier = Modifier.fillMaxWidth()) {
                Text("Logs & Protocols", style = MaterialTheme.typography.titleMedium, modifier = Modifier.weight(1f))
                TextButton(onClick = { protocols = NativeBridge.getProtocols() }) { Text("Refresh") }
            }

            protocols.forEach { proto ->
                Card(modifier = Modifier.fillMaxWidth()) {
                    Column(modifier = Modifier.padding(10.dp)) {
                        Text(proto.name, fontWeight = FontWeight.SemiBold)
                        Spacer(Modifier.height(4.dp))
                        proto.lines.takeLast(12).forEach { line ->
                            Text(line, style = MaterialTheme.typography.bodySmall)
                        }
                    }
                }
            }
        }
    }

    if (isWide) {
        Row(modifier = Modifier.fillMaxSize().padding(12.dp), horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            SettingsPane(Modifier.weight(1f).fillMaxHeight().verticalScroll(rememberScrollState()))
            VerticalDivider()
            ModulesAndLogsPane(Modifier.weight(1f).fillMaxHeight().verticalScroll(rememberScrollState()))
        }
    } else {
        Column(
            modifier = Modifier.fillMaxSize().verticalScroll(rememberScrollState()).padding(12.dp),
            verticalArrangement = Arrangement.spacedBy(10.dp)
        ) {
            SettingsPane(Modifier.fillMaxWidth())
            HorizontalDivider()
            ModulesAndLogsPane(Modifier.fillMaxWidth())
        }
    }
}
