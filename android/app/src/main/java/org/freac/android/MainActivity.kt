package org.freac.android

import android.Manifest
import android.content.pm.PackageManager
import android.net.Uri
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.padding
import androidx.compose.material.icons.Icons
import androidx.compose.material.icons.filled.ContentCut
import androidx.compose.material.icons.filled.LibraryMusic
import androidx.compose.material.icons.filled.Settings
import androidx.compose.material.icons.filled.Tune
import androidx.compose.material3.ExperimentalMaterial3Api
import androidx.compose.material3.Icon
import androidx.compose.material3.LinearProgressIndicator
import androidx.compose.material3.NavigationBar
import androidx.compose.material3.NavigationBarItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalContext
import androidx.core.content.ContextCompat
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import org.freac.android.core.ComponentInfo
import org.freac.android.core.NativeBridge
import org.freac.android.core.SafAndModuleHelper
import org.freac.android.ui.EncoderDspScreen
import org.freac.android.ui.FreacTheme
import org.freac.android.ui.HostPromptDialogs
import org.freac.android.ui.JoblistScreen
import org.freac.android.ui.SettingsModulesScreen
import org.freac.android.ui.SplitterScreen

class MainActivity : ComponentActivity() {
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) {
            requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 100)
        }

        setContent {
            FreacMainApp()
        }
    }
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun FreacMainApp() {
    val context = LocalContext.current
    val scope = rememberCoroutineScope()
    val snackbarHostState = remember { SnackbarHostState() }

    val tracks by NativeBridge.tracks.collectAsState()
    val components by NativeBridge.components.collectAsState()
    val conversion by NativeBridge.conversion.collectAsState()
    val player by NativeBridge.player.collectAsState()
    val jobStatus by NativeBridge.jobStatus.collectAsState()
    val activePrompt by NativeBridge.activePrompt.collectAsState()

    var activeTab by remember { mutableIntStateOf(0) }
    var zeroAnimation by remember {
        mutableStateOf(NativeBridge.nativeGetConfigInt("Android", "ZeroAnimation", 1) != 0)
    }
    var selectedEncoderId by remember {
        mutableStateOf(NativeBridge.nativeGetConfigString("Settings", "Encoder", "lame-enc"))
    }

    val encoders = remember(components) { components.filter { it.type == ComponentInfo.TYPE_ENCODER } }

    LaunchedEffect(Unit) {
        NativeBridge.messages.collect { (_, msg) ->
            snackbarHostState.showSnackbar(msg)
        }
    }

    LaunchedEffect(Unit) {
        NativeBridge.jobErrors.collect { (errors, warnings) ->
            val summary = (errors + warnings).take(3).joinToString("\n")
            if (summary.isNotBlank()) snackbarHostState.showSnackbar(summary)
        }
    }

    val audioPicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.OpenMultipleDocuments()
    ) { uris: List<Uri> ->
        if (uris.isNotEmpty()) {
            scope.launch(Dispatchers.IO) {
                val nativeInputs = SafAndModuleHelper.resolveUrisToNativeInputs(context, uris)
                if (nativeInputs.isNotEmpty()) {
                    NativeBridge.nativeAddFiles(nativeInputs.toTypedArray())
                }
            }
        }
    }

    val packPicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.OpenDocument()
    ) { uri: Uri? ->
        if (uri != null) {
            scope.launch(Dispatchers.IO) {
                val res = SafAndModuleHelper.installModulePackFromUri(context, uri)
                res.onSuccess { count ->
                    snackbarHostState.showSnackbar("Installed $count module files")
                }.onFailure { err ->
                    snackbarHostState.showSnackbar("Pack install failed: ${err.message}")
                }
            }
        }
    }

    FreacTheme(zeroAnimation = zeroAnimation) {
        Scaffold(
            topBar = {
                Column {
                    TopAppBar(title = { Text("fre:ac") })
                    jobStatus?.let { status ->
                        LinearProgressIndicator(
                            progress = { (status.progressPerMille / 1000f).coerceIn(0f, 1f) }
                        )
                    }
                }
            },
            snackbarHost = { SnackbarHost(snackbarHostState) },
            bottomBar = {
                NavigationBar {
                    NavigationBarItem(
                        selected = activeTab == 0,
                        onClick = { activeTab = 0 },
                        icon = { Icon(Icons.Default.LibraryMusic, contentDescription = null) },
                        label = { Text("Joblist") }
                    )
                    NavigationBarItem(
                        selected = activeTab == 1,
                        onClick = { activeTab = 1 },
                        icon = { Icon(Icons.Default.Tune, contentDescription = null) },
                        label = { Text("Encoder/DSP") }
                    )
                    NavigationBarItem(
                        selected = activeTab == 2,
                        onClick = { activeTab = 2 },
                        icon = { Icon(Icons.Default.ContentCut, contentDescription = null) },
                        label = { Text("Splitter") }
                    )
                    NavigationBarItem(
                        selected = activeTab == 3,
                        onClick = { activeTab = 3 },
                        icon = { Icon(Icons.Default.Settings, contentDescription = null) },
                        label = { Text("Settings") }
                    )
                }
            }
        ) { padding ->
            Column(modifier = Modifier.padding(padding)) {
                when (activeTab) {
                    0 -> JoblistScreen(
                        tracks = tracks,
                        conversion = conversion,
                        player = player,
                        selectedEncoderId = selectedEncoderId,
                        encoders = encoders,
                        onPickFiles = { audioPicker.launch(arrayOf("audio/*", "*/*")) },
                        onSelectEncoder = { id ->
                            selectedEncoderId = id
                            NativeBridge.nativeSetConfigString("Settings", "Encoder", id)
                        }
                    )
                    1 -> EncoderDspScreen(
                        components = components,
                        selectedEncoderId = selectedEncoderId,
                        onSelectEncoder = { id ->
                            selectedEncoderId = id
                            NativeBridge.nativeSetConfigString("Settings", "Encoder", id)
                        }
                    )
                    2 -> SplitterScreen()
                    3 -> SettingsModulesScreen(
                        zeroAnimation = zeroAnimation,
                        onToggleZeroAnimation = { enabled ->
                            zeroAnimation = enabled
                            NativeBridge.nativeSetConfigInt("Android", "ZeroAnimation", if (enabled) 1 else 0)
                        },
                        onInstallPackClick = { packPicker.launch(arrayOf("application/zip", "*/*")) }
                    )
                }
            }
        }

        HostPromptDialogs(activePrompt)
    }
}
