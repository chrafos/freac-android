package org.freac.android.ui

import android.graphics.BitmapFactory
import androidx.compose.foundation.Image
import androidx.compose.foundation.clickable
import androidx.compose.foundation.horizontalScroll
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.size
import androidx.compose.foundation.layout.width
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.verticalScroll
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.Add
import androidx.compose.material.icons.filled.Album
import androidx.compose.material.icons.filled.Delete
import androidx.compose.material.icons.filled.Edit
import androidx.compose.material.icons.filled.FolderOpen
import androidx.compose.material.icons.filled.Pause
import androidx.compose.material.icons.filled.PlayArrow
import androidx.compose.material.icons.filled.SkipNext
import androidx.compose.material.icons.filled.Stop
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Card
import androidx.compose.material3.CardDefaults
import androidx.compose.material3.Checkbox
import androidx.compose.material3.FilledTonalButton
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.Icon
import androidx.compose.material3.IconButton
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.Slider
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.graphics.asImageBitmap
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.text.font.FontWeight
import androidx.compose.ui.text.style.TextOverflow
import androidx.compose.ui.unit.dp
import org.freac.android.core.ComponentInfo
import org.freac.android.core.ConversionProgressState
import org.freac.android.core.NativeBridge
import org.freac.android.core.PlayerState
import org.freac.android.core.TrackItem
import org.freac.android.service.ConversionService

@Composable
fun JoblistScreen(
    tracks: List<TrackItem>,
    conversion: ConversionProgressState,
    player: PlayerState,
    selectedEncoderId: String,
    encoders: List<ComponentInfo>,
    isCompact: Boolean = true,
    onPickFiles: () -> Unit,
    onPickFolder: () -> Unit = {},
    onSelectEncoder: (String) -> Unit
) {
    val context = LocalContext.current
    var editingIndex by remember { mutableStateOf<Int?>(null) }

    Column(modifier = Modifier.fillMaxSize().padding(12.dp)) {
        // Top action bar: horizontally scrollable so buttons never squeeze labels
        // into vertical text on narrow phones.
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .horizontalScroll(rememberScrollState())
                .padding(vertical = 2.dp),
            horizontalArrangement = Arrangement.spacedBy(8.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            Button(onClick = onPickFiles) {
                Icon(Icons.Default.Add, contentDescription = null)
                Spacer(Modifier.width(4.dp))
                Text("Add Audio", maxLines = 1, softWrap = false)
            }
            OutlinedButton(onClick = onPickFolder) {
                Icon(Icons.Default.FolderOpen, contentDescription = null)
                Spacer(Modifier.width(4.dp))
                Text("Add Folder", maxLines = 1, softWrap = false)
            }

            if (!conversion.isConverting) {
                Button(
                    onClick = {
                        if (NativeBridge.nativeStartConversion()) {
                            ConversionService.startConversion(context)
                        }
                    },
                    enabled = tracks.any { it.marked }
                ) {
                    Icon(Icons.Default.PlayArrow, contentDescription = null)
                    Spacer(Modifier.width(4.dp))
                    Text("Convert (${tracks.count { it.marked }})", maxLines = 1, softWrap = false)
                }
            } else {
                FilledTonalButton(onClick = {
                    if (conversion.isPaused) NativeBridge.nativeResumeConversion()
                    else NativeBridge.nativePauseConversion()
                }) {
                    Icon(if (conversion.isPaused) Icons.Default.PlayArrow else Icons.Default.Pause, contentDescription = null)
                    Text(if (conversion.isPaused) "Resume" else "Pause", maxLines = 1, softWrap = false)
                }
                IconButton(onClick = { NativeBridge.nativeSkipTrackConversion() }) {
                    Icon(Icons.Default.SkipNext, contentDescription = "Skip Track")
                }
                IconButton(onClick = { NativeBridge.nativeStopConversion() }) {
                    Icon(Icons.Default.Stop, contentDescription = "Stop")
                }
            }
        }

        // Selection + encoder badge row (horizontally scrollable on narrow phones)
        Row(
            modifier = Modifier
                .fillMaxWidth()
                .horizontalScroll(rememberScrollState())
                .padding(vertical = if (isCompact) 4.dp else 6.dp),
            horizontalArrangement = Arrangement.spacedBy(4.dp),
            verticalAlignment = Alignment.CenterVertically
        ) {
            TextButton(onClick = { NativeBridge.nativeSelectAll() }) { Text("All") }
            TextButton(onClick = { NativeBridge.nativeSelectNone() }) { Text("None") }
            TextButton(onClick = { NativeBridge.nativeToggleSelection() }) { Text("Invert") }
            TextButton(
                onClick = { NativeBridge.nativeRemoveAllTracks() },
                enabled = tracks.isNotEmpty()
            ) { Text("Clear") }
            val encName = encoders.firstOrNull { it.id == selectedEncoderId }?.name ?: selectedEncoderId
            OutlinedButton(onClick = {
                val idx = encoders.indexOfFirst { it.id == selectedEncoderId }
                if (encoders.isNotEmpty()) {
                    val next = encoders[(idx + 1) % encoders.size]
                    onSelectEncoder(next.id)
                }
            }) {
                Text(encName, maxLines = 1, overflow = TextOverflow.Ellipsis)
            }
        }

        // Active conversion progress card
        if (conversion.isConverting) {
            Card(
                modifier = Modifier.fillMaxWidth().padding(bottom = 8.dp),
                colors = CardDefaults.cardColors(containerColor = MaterialTheme.colorScheme.primaryContainer)
            ) {
                Column(modifier = Modifier.padding(12.dp)) {
                    Text(
                        "${conversion.currentTrackLabel} (${conversion.decoderName} -> ${conversion.encoderName})",
                        style = MaterialTheme.typography.bodyMedium,
                        fontWeight = FontWeight.SemiBold,
                        maxLines = 1,
                        overflow = TextOverflow.Ellipsis
                    )
                    Spacer(Modifier.height(6.dp))
                    LinearProgressIndicator(
                        progress = { (conversion.trackProgressPerMille / 1000f).coerceIn(0f, 1f) },
                        modifier = Modifier.fillMaxWidth()
                    )
                    Spacer(Modifier.height(4.dp))
                    LinearProgressIndicator(
                        progress = { (conversion.totalProgressPerMille / 1000f).coerceIn(0f, 1f) },
                        modifier = Modifier.fillMaxWidth()
                    )
                    Spacer(Modifier.height(4.dp))
                    Text(
                        "Total: ${conversion.totalProgressPerMille / 10}%  |  ETA ${conversion.totalSecondsLeft}s",
                        style = MaterialTheme.typography.labelSmall
                    )
                }
            }
        }

        // Mini AAudio player bar
        if (player.isPlaying) {
            Card(modifier = Modifier.fillMaxWidth().padding(bottom = 8.dp)) {
                Row(
                    modifier = Modifier.padding(horizontal = 12.dp, vertical = 6.dp),
                    verticalAlignment = Alignment.CenterVertically
                ) {
                    IconButton(onClick = {
                        if (player.isPaused) NativeBridge.nativeResumePlayback()
                        else NativeBridge.nativePausePlayback()
                    }) {
                        Icon(if (player.isPaused) Icons.Default.PlayArrow else Icons.Default.Pause, contentDescription = "Play/Pause")
                    }
                    Slider(
                        value = (player.progressPerMille / 1000f).coerceIn(0f, 1f),
                        onValueChange = { NativeBridge.nativeSeekPlayback((it * 1000).toInt()) },
                        modifier = Modifier.weight(1f)
                    )
                    IconButton(onClick = { NativeBridge.nativeStopPlayback() }) {
                        Icon(Icons.Default.Stop, contentDescription = "Stop Playback")
                    }
                }
            }
        }

        if (tracks.isEmpty()) {
            Column(
                modifier = Modifier.fillMaxSize(),
                horizontalAlignment = Alignment.CenterHorizontally,
                verticalArrangement = Arrangement.Center
            ) {
                Text("Joblist is empty", style = MaterialTheme.typography.titleMedium)
                Spacer(Modifier.height(4.dp))
                Text(
                    "Tap Add Audio to load FLAC, MP3, Opus, Ogg, AAC/M4A, ALAC, WAV, or CUE files.",
                    style = MaterialTheme.typography.bodySmall
                )
            }
        } else {
            LazyColumn(modifier = Modifier.fillMaxSize()) {
                itemsIndexed(tracks, key = { _, item -> item.trackId }) { index, track ->
                    val displayTitle = track.title.ifBlank { track.fileName.substringAfterLast('/') }
                    val displayArtist = track.artist.ifBlank { "Unknown Artist" }
                    val specText = "${track.rate / 1000.0}kHz ${track.bits}b ${track.channels}ch"

                    Row(
                        modifier = Modifier
                            .fillMaxWidth()
                            .clickable { editingIndex = index }
                            .padding(vertical = 6.dp),
                        verticalAlignment = Alignment.CenterVertically
                    ) {
                        Checkbox(
                            checked = track.marked,
                            onCheckedChange = { checked -> NativeBridge.nativeSetTrackMarked(index, checked) }
                        )
                        Column(modifier = Modifier.weight(1f)) {
                            Text(displayTitle, fontWeight = FontWeight.Medium, maxLines = 1, overflow = TextOverflow.Ellipsis)
                            Text(
                                "$displayArtist${if (track.album.isNotBlank()) " - ${track.album}" else ""} | $specText",
                                style = MaterialTheme.typography.bodySmall,
                                maxLines = 1,
                                overflow = TextOverflow.Ellipsis
                            )
                        }
                        IconButton(onClick = { NativeBridge.nativePlayTrackAt(index) }) {
                            Icon(Icons.Default.PlayArrow, contentDescription = "Play")
                        }
                        IconButton(onClick = { editingIndex = index }) {
                            Icon(Icons.Default.Edit, contentDescription = "Edit Tags")
                        }
                        IconButton(onClick = { NativeBridge.nativeRemoveTrackAt(index) }) {
                            Icon(Icons.Default.Delete, contentDescription = "Remove")
                        }
                    }
                    HorizontalDivider()
                }
            }
        }
    }

    editingIndex?.let { idx ->
        if (idx in tracks.indices) {
            TagEditorDialog(
                index = idx,
                track = tracks[idx],
                onDismiss = { editingIndex = null }
            )
        }
    }
}

@Composable
private fun TagEditorDialog(index: Int, track: TrackItem, onDismiss: () -> Unit) {
    var artist by remember { mutableStateOf(track.artist) }
    var title by remember { mutableStateOf(track.title) }
    var album by remember { mutableStateOf(track.album) }
    var albumArtist by remember { mutableStateOf(track.albumArtist) }
    var genre by remember { mutableStateOf(track.genre) }
    var comment by remember { mutableStateOf(track.comment) }
    var year by remember { mutableStateOf(if (track.year > 0) track.year.toString() else "") }
    var trackNum by remember { mutableStateOf(if (track.track > 0) track.track.toString() else "") }
    var numTracks by remember { mutableStateOf(if (track.numTracks > 0) track.numTracks.toString() else "") }
    var disc by remember { mutableStateOf(if (track.disc > 0) track.disc.toString() else "") }
    var numDiscs by remember { mutableStateOf(if (track.numDiscs > 0) track.numDiscs.toString() else "") }

    val coverBytes = remember(track.trackId) {
        if (track.hasCoverArt) NativeBridge.nativeGetTrackCoverArt(index) else null
    }
    val coverBitmap = remember(coverBytes) {
        coverBytes?.let { BitmapFactory.decodeByteArray(it, 0, it.size)?.asImageBitmap() }
    }

    AlertDialog(
        onDismissRequest = onDismiss,
        title = { Text("Edit Tags & Cover Art") },
        text = {
            Column(modifier = Modifier.verticalScroll(rememberScrollState()), verticalArrangement = Arrangement.spacedBy(8.dp)) {
                if (coverBitmap != null) {
                    Image(bitmap = coverBitmap, contentDescription = "Cover Art", modifier = Modifier.size(96.dp))
                } else {
                    Row(verticalAlignment = Alignment.CenterVertically) {
                        Icon(Icons.Default.Album, contentDescription = null)
                        Spacer(Modifier.width(6.dp))
                        Text("No embedded cover art", style = MaterialTheme.typography.bodySmall)
                    }
                }
                OutlinedTextField(value = title, onValueChange = { title = it }, label = { Text("Title") }, singleLine = true)
                OutlinedTextField(value = artist, onValueChange = { artist = it }, label = { Text("Artist") }, singleLine = true)
                OutlinedTextField(value = album, onValueChange = { album = it }, label = { Text("Album") }, singleLine = true)
                OutlinedTextField(value = albumArtist, onValueChange = { albumArtist = it }, label = { Text("Album Artist") }, singleLine = true)
                OutlinedTextField(value = genre, onValueChange = { genre = it }, label = { Text("Genre") }, singleLine = true)
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(value = year, onValueChange = { year = it }, label = { Text("Year") }, modifier = Modifier.weight(1f), singleLine = true)
                    OutlinedTextField(value = trackNum, onValueChange = { trackNum = it }, label = { Text("Track") }, modifier = Modifier.weight(1f), singleLine = true)
                    OutlinedTextField(value = numTracks, onValueChange = { numTracks = it }, label = { Text("Of") }, modifier = Modifier.weight(1f), singleLine = true)
                }
                Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                    OutlinedTextField(value = disc, onValueChange = { disc = it }, label = { Text("Disc") }, modifier = Modifier.weight(1f), singleLine = true)
                    OutlinedTextField(value = numDiscs, onValueChange = { numDiscs = it }, label = { Text("Total Discs") }, modifier = Modifier.weight(1f), singleLine = true)
                }
                OutlinedTextField(value = comment, onValueChange = { comment = it }, label = { Text("Comment") })
                if (track.trackGain.isNotBlank() || track.albumGain.isNotBlank()) {
                    Text("ReplayGain: track ${track.trackGain}, album ${track.albumGain}", style = MaterialTheme.typography.labelSmall)
                }
            }
        },
        confirmButton = {
            Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                TextButton(onClick = {
                    NativeBridge.nativeQueryCDDBForTrack(index)
                    onDismiss()
                }) { Text("CDDB Lookup") }
                Button(onClick = {
                    NativeBridge.nativeUpdateTrackTags(
                        index = index,
                        artist = artist,
                        title = title,
                        album = album,
                        albumArtist = albumArtist,
                        genre = genre,
                        comment = comment,
                        year = year.toIntOrNull() ?: -1,
                        trackNum = trackNum.toIntOrNull() ?: -1,
                        numTracks = numTracks.toIntOrNull() ?: -1,
                        disc = disc.toIntOrNull() ?: 0,
                        numDiscs = numDiscs.toIntOrNull() ?: 0
                    )
                    onDismiss()
                }) { Text("Save") }
            }
        },
        dismissButton = { TextButton(onClick = onDismiss) { Text("Cancel") } }
    )
}
