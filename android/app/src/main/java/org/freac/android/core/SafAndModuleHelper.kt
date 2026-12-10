package org.freac.android.core

import android.content.Context
import android.net.Uri
import android.os.ParcelFileDescriptor
import android.provider.DocumentsContract
import android.provider.OpenableColumns
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.util.zip.ZipInputStream

/**
 * Resolves SAF content:// URIs to fd://<num> streams for smooth::IO::DriverFD
 * and stages local/downloaded BoCA module packs into appData/boca/.
 */
object SafAndModuleHelper {
    private val openFds = ArrayList<ParcelFileDescriptor>()

    fun resolveUrisToNativeInputs(context: Context, uris: List<Uri>): List<String> {
        val result = ArrayList<String>(uris.size)
        val resolver = context.contentResolver
        for (uri in uris) {
            if (uri.scheme == "file" && uri.path != null) {
                result.add(uri.path!!)
                continue
            }
            val pfd = resolver.openFileDescriptor(uri, "r") ?: continue
            synchronized(openFds) {
                openFds.add(pfd)
            }
            // Append the display name so extension-based decoder probing works;
            // BoCA::AS::Registry::CreateDecoderForStream matches on file extension.
            val displayName = queryDisplayName(context, uri)?.replace('/', '_')?.ifBlank { null }
            result.add(
                if (displayName != null) "fd://${pfd.fd}/$displayName" else "fd://${pfd.fd}"
            )
        }
        return result
    }

    fun queryDisplayName(context: Context, uri: Uri): String? {
        context.contentResolver.query(uri, arrayOf(OpenableColumns.DISPLAY_NAME), null, null, null)?.use { cursor ->
            if (cursor.moveToFirst()) {
                val idx = cursor.getColumnIndex(OpenableColumns.DISPLAY_NAME)
                if (idx >= 0) return cursor.getString(idx)
            }
        }
        return uri.lastPathSegment
    }

    /**
     * Recursively enumerates audio files under a SAF tree URI (OpenDocumentTree)
     * and returns fd:// inputs for NativeBridge.nativeAddFiles.
     */
    fun resolveTreeToNativeInputs(context: Context, treeUri: Uri): List<String> {
        val resolver = context.contentResolver
        val rootDocId = DocumentsContract.getTreeDocumentId(treeUri)
        val rootDoc = DocumentsContract.buildDocumentUriUsingTree(treeUri, rootDocId)
        val uris = ArrayList<Uri>()

        fun walk(docUri: Uri) {
            val childrenUri = DocumentsContract.buildChildDocumentsUriUsingTree(
                docUri,
                DocumentsContract.getDocumentId(docUri)
            )
            runCatching {
                resolver.query(
                    childrenUri,
                    arrayOf(
                        DocumentsContract.Document.COLUMN_DOCUMENT_ID,
                        DocumentsContract.Document.COLUMN_MIME_TYPE,
                        DocumentsContract.Document.COLUMN_DISPLAY_NAME
                    ),
                    null, null, null
                )?.use { cursor ->
                    while (cursor.moveToNext()) {
                        val docId = cursor.getString(0)
                        val mime = cursor.getString(1)
                        val childUri = DocumentsContract.buildDocumentUriUsingTree(treeUri, docId)
                        if (mime == DocumentsContract.Document.MIME_TYPE_DIR) {
                            walk(childUri)
                        } else if (mime.startsWith("audio/") || mime == "application/ogg" ||
                            mime == "application/octet-stream" || mime == "video/ogg"
                        ) {
                            uris.add(childUri)
                        }
                    }
                }
            }
        }

        walk(rootDoc)

        return resolveUrisToNativeInputs(context, uris)
    }

    fun releaseOpenDescriptors() {
        synchronized(openFds) {
            for (pfd in openFds) {
                runCatching { pfd.close() }
            }
            openFds.clear()
        }
    }

    /**
     * Installs an optional BoCA module pack zip (ai-denoise, extra-codecs, cd-ripper)
     * into <filesDir>/freac/boca/ and calls NativeBridge.reloadExternalComponents().
     */
    fun installModulePackFromUri(context: Context, zipUri: Uri): Result<Int> = runCatching {
        val targetRoot = File(context.filesDir, "freac/boca").apply { mkdirs() }
        val codecsDir = File(targetRoot, "codecs").apply { mkdirs() }
        var installedCount = 0

        context.contentResolver.openInputStream(zipUri)?.use { raw ->
            ZipInputStream(raw).use { zis ->
                var entry = zis.nextEntry
                while (entry != null) {
                    val name = entry.name.substringAfterLast('/')
                    if (!entry.isDirectory && name.endsWith(".so")) {
                        val destDir = if (entry.name.contains("codecs/") || !name.startsWith("libboca_") && !name.startsWith("libfreac_")) {
                            codecsDir
                        } else {
                            targetRoot
                        }
                        val outFile = File(destDir, name)
                        FileOutputStream(outFile).use { fos -> zis.copyTo(fos) }
                        outFile.setReadable(true, false)
                        outFile.setExecutable(true, false)
                        installedCount++
                    }
                    zis.closeEntry()
                    entry = zis.nextEntry
                }
            }
        } ?: error("Cannot open module archive")

        NativeBridge.reloadExternalComponents()
        installedCount
    }

    fun listInstalledPackLibs(context: Context): List<String> {
        val root = File(context.filesDir, "freac/boca")
        if (!root.exists()) return emptyList()
        return root.walkTopDown()
            .filter { it.isFile && it.name.endsWith(".so") }
            .map { it.relativeTo(root).path }
            .sorted()
            .toList()
    }

    fun removeInstalledPackLib(context: Context, relPath: String): Boolean {
        val file = File(File(context.filesDir, "freac/boca"), relPath)
        val ok = file.exists() && file.delete()
        if (ok) NativeBridge.reloadExternalComponents()
        return ok
    }
}
