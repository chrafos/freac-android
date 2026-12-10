package org.freac.android

import android.app.Application
import android.os.Environment
import org.freac.android.core.NativeBridge
import java.io.File

class FreacApp : Application() {
    override fun onCreate() {
        super.onCreate()
        val appDir = applicationInfo.nativeLibraryDir
        val dataDir = File(filesDir, "").apply { mkdirs() }.absolutePath
        val cacheDirPath = cacheDir.apply { mkdirs() }.absolutePath
        val resDir = File(filesDir, "resources").apply { mkdirs() }.absolutePath
        val tempDir = File(cacheDir, "tmp").apply { mkdirs() }.absolutePath
        val defaultOut = File(
            getExternalFilesDir(Environment.DIRECTORY_MUSIC) ?: filesDir,
            "freac-output"
        ).apply { mkdirs() }.absolutePath

        NativeBridge.initEngineIfNeeded(
            appDir = appDir,
            dataDir = dataDir,
            cacheDir = cacheDirPath,
            resDir = resDir,
            tempDir = tempDir,
            defaultOutDir = defaultOut
        )
    }

    override fun onTerminate() {
        NativeBridge.shutdownEngine()
        super.onTerminate()
    }
}
