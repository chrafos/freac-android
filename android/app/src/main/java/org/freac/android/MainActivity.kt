package org.freac.android

import android.Manifest
import android.content.pm.PackageManager
import android.content.res.Configuration
import android.net.Uri
import android.os.Build
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.enableEdgeToEdge
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.width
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
import androidx.compose.material3.NavigationRail
import androidx.compose.material3.NavigationRailItem
import androidx.compose.material3.Scaffold
import androidx.compose.material3.SnackbarHost
import androidx.compose.material3.SnackbarHostState
import androidx.compose.material3.Text
import androidx.compose.material3.TopAppBar
import androidx.compose.material3.VerticalDivider
import androidx.compose.material3.windowsizeclass.ExperimentalMaterial3WindowSizeClassApi
import androidx.compose.material3.windowsizeclass.WindowWidthSizeClass
import androidx.compose.material3.windowsizeclass.calculateWindowSizeClass
import androidx.compose.runtime.Composable
import androidx.compose.runtime.LaunchedEffect
import androidx.compose.runtime.collectAsState
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.rememberCoroutineScope
import androidx.compose.runtime.saveable.rememberSaveable
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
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
    @OptIn(ExperimentalMaterial3WindowSizeClassApi::class)
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        enableEdgeToEdge()

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.TIRAMISU &&
            ContextCompat.checkSelfPermission(this, Manifest.permission.POST_NOTIFICATIONS) != PackageManager.PERMISSION_GRANTED
        ) {
            requestPermissions(arrayOf(Manifest.permission.POST_NOTIFICATIONS), 100)
        }

        setContent {
            val windowSizeClass = calculateWindowSizeClass(this)
            FreacMainApp(widthSizeClass = windowSizeClass.widthSizeClass)
        }
    }
}

private enum class NavTab(val index: Int, val label: String) {
    JOBLIST(0, "Joblist"),
    ENCODER(1, "Encoder/DSP"),
    SPLITTER(2, "Splitter"),
    SETTINGS(3, "Settings")
}

@OptIn(ExperimentalMaterial3Api::class)
@Composable
fun FreacMainApp(widthSizeClass: WindowWidthSizeClass) {
    val context = LocalContext.current
    val configuration = LocalConfiguration.current
    val scope = rememberCoroutineScope()
    val snackbarHostState = remember { SnackbarHostState() }

    val isLandscape = configuration.orientation == Configuration.ORIENTATION_LANDSCAPE
    val isTablet = widthSizeClass == WindowWidthSizeClass.Expanded
    val useSideRail = isLandscape || widthSizeClass != WindowWidthSizeClass.Compact

    val tracks by NativeBridge.tracks.collectAsState()
    val components by NativeBridge.components.collectAsState()
    val conversion by NativeBridge.conversion.collectAsState()
    val player by NativeBridge.player.collectAsState()
    val jobStatus by NativeBridge.jobStatus.collectAsState()
    val activePrompt by NativeBridge.activePrompt.collectAsState()

    var activeTab by rememberSaveable { mutableIntStateOf(0) }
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

    val folderPicker = rememberLauncherForActivityResult(
        contract = ActivityResultContracts.OpenDocumentTree()
    ) { uri: Uri? ->
        if (uri != null) {
            scope.launch(Dispatchers.IO) {
                val nativeInputs = SafAndModuleHelper.resolveTreeToNativeInputs(context, uri)
                if (nativeInputs.isNotEmpty()) {
                    NativeBridge.nativeAddFiles(nativeInputs.toTypedArray())
                } else {
                    snackbarHostState.showSnackbar("No audio files found in folder")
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

    fun tabIcon(tab: NavTab) = when (tab) {
        NavTab.JOBLIST -> Icons.Default.LibraryMusic
        NavTab.ENCODER -> Icons.Default.Tune
        NavTab.SPLITTER -> Icons.Default.ContentCut
        NavTab.SETTINGS -> Icons.Default.Settings
    }

    FreacTheme(zeroAnimation = zeroAnimation) {
        Scaffold(
            topBar = {
                Column {
                    if (!isLandscape || isTablet) {
                        TopAppBar(title = { Text("fre:ac") })
                    }
                    jobStatus?.let { status ->
                        LinearProgressIndicator(
                            progress = { (status.progressPerMille / 1000f).coerceIn(0f, 1f) },
                            modifier = Modifier.fillMaxWidth()
                        )
                    }
                }
            },
            snackbarHost = { SnackbarHost(snackbarHostState) },
            bottomBar = {
                if (!useSideRail) {
                    NavigationBar {
                        NavTab.entries.forEach { tab ->
                            NavigationBarItem(
                                selected = activeTab == tab.index,
                                onClick = { activeTab = tab.index },
                                icon = { Icon(tabIcon(tab), contentDescription = null) },
                                label = { Text(tab.label) }
                            )
                        }
                    }
                }
            }
        ) { padding ->
            Row(modifier = Modifier.fillMaxSize().padding(padding)) {
                if (useSideRail) {
                    NavigationRail(modifier = Modifier.fillMaxHeight()) {
                        NavTab.entries.forEach { tab ->
                            NavigationRailItem(
                                selected = activeTab == tab.index,
                                onClick = { activeTab = tab.index },
                                icon = { Icon(tabIcon(tab), contentDescription = null) },
                                label = { Text(tab.label) }
                            )
                        }
                    }
                    VerticalDivider()
                }

                // On tablets (Expanded width), show Joblist alongside active tool/config pane
                if (isTablet && activeTab == 0) {
                    Row(modifier = Modifier.fillMaxSize()) {
                        Column(modifier = Modifier.weight(1.35f).fillMaxHeight()) {
                            JoblistScreen(
                                tracks = tracks,
                                conversion = conversion,
                                player = player,
                                selectedEncoderId = selectedEncoderId,
                                encoders = encoders,
                                isCompact = false,
                                onPickFiles = { audioPicker.launch(arrayOf("audio/*", "*/*")) },
                                onPickFolder = { folderPicker.launch(null) },
                                onSelectEncoder = { id ->
                                    selectedEncoderId = id
                                    NativeBridge.nativeSetConfigString("Settings", "Encoder", id)
                                }
                            )
                        }
                        VerticalDivider()
                        Column(modifier = Modifier.width(380.dp).fillMaxHeight()) {
                            EncoderDspScreen(
                                components = components,
                                selectedEncoderId = selectedEncoderId,
                                isWide = false,
                                onSelectEncoder = { id ->
                                    selectedEncoderId = id
                                    NativeBridge.nativeSetConfigString("Settings", "Encoder", id)
                                }
                            )
                        }
                    }
                } else {
                    Column(modifier = Modifier.weight(1f).fillMaxHeight()) {
                        when (activeTab) {
                            0 -> JoblistScreen(
                                tracks = tracks,
                                conversion = conversion,
                                player = player,
                                selectedEncoderId = selectedEncoderId,
                                encoders = encoders,
                                isCompact = !useSideRail,
                                onPickFiles = { audioPicker.launch(arrayOf("audio/*", "*/*")) },
                                onPickFolder = { folderPicker.launch(null) },
                                onSelectEncoder = { id ->
                                    selectedEncoderId = id
                                    NativeBridge.nativeSetConfigString("Settings", "Encoder", id)
                                }
                            )
                            1 -> EncoderDspScreen(
                                components = components,
                                selectedEncoderId = selectedEncoderId,
                                isWide = useSideRail,
                                onSelectEncoder = { id ->
                                    selectedEncoderId = id
                                    NativeBridge.nativeSetConfigString("Settings", "Encoder", id)
                                }
                            )
                            2 -> SplitterScreen(isWide = useSideRail)
                            3 -> SettingsModulesScreen(
                                zeroAnimation = zeroAnimation,
                                isWide = useSideRail,
                                onToggleZeroAnimation = { enabled ->
                                    zeroAnimation = enabled
                                    NativeBridge.nativeSetConfigInt("Android", "ZeroAnimation", if (enabled) 1 else 0)
                                },
                                onInstallPackClick = { packPicker.launch(arrayOf("application/zip", "*/*")) }
                            )
                        }
                    }
                }
            }
        }

        HostPromptDialogs(activePrompt)
    }
}
