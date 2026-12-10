package org.freac.android.ui

import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.Spacer
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.material3.AlertDialog
import androidx.compose.material3.Button
import androidx.compose.material3.Checkbox
import androidx.compose.material3.HorizontalDivider
import androidx.compose.material3.OutlinedTextField
import androidx.compose.material3.RadioButton
import androidx.compose.material3.Text
import androidx.compose.material3.TextButton
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateListOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.unit.dp
import org.freac.android.core.HostPromptRequest
import org.freac.android.core.NativeBridge
import org.json.JSONArray

@Composable
fun HostPromptDialogs(prompt: HostPromptRequest?) {
    if (prompt == null) return

    when (prompt) {
        is HostPromptRequest.LossyToLossless -> {
            var doNotWarnAgain by remember(prompt.id) { mutableStateOf(false) }
            AlertDialog(
                onDismissRequest = {
                    prompt.result.complete(0)
                    NativeBridge.clearPrompt()
                },
                title = { Text("Lossy to Lossless Warning") },
                text = {
                    Column {
                        Text(prompt.message)
                        Spacer(Modifier.height(8.dp))
                        Row(verticalAlignment = Alignment.CenterVertically) {
                            Checkbox(checked = doNotWarnAgain, onCheckedChange = { doNotWarnAgain = it })
                            Text("Do not warn again")
                        }
                    }
                },
                confirmButton = {
                    Button(onClick = {
                        prompt.result.complete(if (doNotWarnAgain) 2 else 1)
                        NativeBridge.clearPrompt()
                    }) { Text("Continue") }
                },
                dismissButton = {
                    TextButton(onClick = {
                        prompt.result.complete(0)
                        NativeBridge.clearPrompt()
                    }) { Text("Cancel") }
                }
            )
        }

        is HostPromptRequest.OverwriteSingle -> {
            AlertDialog(
                onDismissRequest = {
                    prompt.result.complete(0)
                    NativeBridge.clearPrompt()
                },
                title = { Text("File Already Exists") },
                text = { Text("Overwrite existing file?\n${prompt.outputFile}") },
                confirmButton = {
                    Row(horizontalArrangement = Arrangement.spacedBy(8.dp)) {
                        TextButton(onClick = {
                            prompt.result.complete(3) // Skip
                            NativeBridge.clearPrompt()
                        }) { Text("Skip") }
                        TextButton(onClick = {
                            prompt.result.complete(2) // YesAll
                            NativeBridge.clearPrompt()
                        }) { Text("Yes to All") }
                        Button(onClick = {
                            prompt.result.complete(1) // Yes
                            NativeBridge.clearPrompt()
                        }) { Text("Overwrite") }
                    }
                },
                dismissButton = {
                    TextButton(onClick = {
                        prompt.result.complete(0) // Cancel
                        NativeBridge.clearPrompt()
                    }) { Text("Cancel") }
                }
            )
        }

        is HostPromptRequest.OverwriteBatch -> {
            val actions = remember(prompt.id) {
                mutableStateListOf<Int>().apply { repeat(prompt.existingFiles.size) { add(1) } }
            }
            AlertDialog(
                onDismissRequest = {
                    prompt.result.complete(IntArray(prompt.existingFiles.size + 1) { 1 })
                    NativeBridge.clearPrompt()
                },
                title = { Text("Overwrite ${prompt.existingFiles.size} Existing Files") },
                text = {
                    LazyColumn(modifier = Modifier.height(260.dp)) {
                        itemsIndexed(prompt.existingFiles) { idx, path ->
                            Row(
                                modifier = Modifier.fillMaxWidth().padding(vertical = 4.dp),
                                verticalAlignment = Alignment.CenterVertically
                            ) {
                                Checkbox(
                                    checked = actions[idx] == 1,
                                    onCheckedChange = { checked -> actions[idx] = if (checked) 1 else 2 }
                                )
                                Text(path.substringAfterLast('/'), maxLines = 2)
                            }
                            HorizontalDivider()
                        }
                    }
                },
                confirmButton = {
                    Button(onClick = {
                        val out = IntArray(actions.size + 1) { i -> if (i < actions.size) actions[i] else 0 }
                        prompt.result.complete(out)
                        NativeBridge.clearPrompt()
                    }) { Text("Proceed") }
                },
                dismissButton = {
                    TextButton(onClick = {
                        val out = IntArray(actions.size + 1) { i -> if (i < actions.size) actions[i] else 1 }
                        prompt.result.complete(out)
                        NativeBridge.clearPrompt()
                    }) { Text("Cancel") }
                }
            )
        }

        is HostPromptRequest.SelectSingleFormat -> {
            val items = remember(prompt.id) {
                val arr = JSONArray(prompt.formatsJson)
                List(arr.length()) { i ->
                    val o = arr.getJSONObject(i)
                    "${o.optInt("rate")} Hz, ${o.optInt("bits")}-bit${if (o.optBoolean("float")) " float" else ""}, ${o.optInt("channels")} ch"
                }
            }
            var selected by remember(prompt.id) { mutableIntStateOf(0) }
            AlertDialog(
                onDismissRequest = {
                    prompt.result.complete(selected)
                    NativeBridge.clearPrompt()
                },
                title = { Text("Select Single-File Format") },
                text = {
                    Column {
                        items.forEachIndexed { idx, label ->
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                RadioButton(selected = selected == idx, onClick = { selected = idx })
                                Text(label)
                            }
                        }
                    }
                },
                confirmButton = {
                    Button(onClick = {
                        prompt.result.complete(selected)
                        NativeBridge.clearPrompt()
                    }) { Text("Select") }
                }
            )
        }

        is HostPromptRequest.RequestSingleOutputFile -> {
            var path by remember(prompt.id) { mutableStateOf(prompt.defaultFileName) }
            AlertDialog(
                onDismissRequest = {
                    prompt.result.complete(path)
                    NativeBridge.clearPrompt()
                },
                title = { Text("Single Output Filename") },
                text = {
                    OutlinedTextField(
                        value = path,
                        onValueChange = { path = it },
                        label = { Text("Output path") },
                        singleLine = true,
                        modifier = Modifier.fillMaxWidth()
                    )
                },
                confirmButton = {
                    Button(onClick = {
                        prompt.result.complete(path)
                        NativeBridge.clearPrompt()
                    }) { Text("Save") }
                }
            )
        }

        is HostPromptRequest.SelectCDDBMatch -> {
            var selected by remember(prompt.id) { mutableIntStateOf(0) }
            AlertDialog(
                onDismissRequest = {
                    prompt.result.complete(-1)
                    NativeBridge.clearPrompt()
                },
                title = { Text(if (prompt.fuzzy) "Select CDDB Match (Fuzzy)" else "Select CDDB Match") },
                text = {
                    LazyColumn(modifier = Modifier.height(220.dp)) {
                        itemsIndexed(prompt.matches) { idx, m ->
                            Row(verticalAlignment = Alignment.CenterVertically) {
                                RadioButton(selected = selected == idx, onClick = { selected = idx })
                                Text("[${m.category}] ${m.title}")
                            }
                        }
                    }
                },
                confirmButton = {
                    Button(onClick = {
                        prompt.result.complete(selected)
                        NativeBridge.clearPrompt()
                    }) { Text("Select") }
                },
                dismissButton = {
                    TextButton(onClick = {
                        prompt.result.complete(-1)
                        NativeBridge.clearPrompt()
                    }) { Text("Cancel") }
                }
            )
        }
    }
}
