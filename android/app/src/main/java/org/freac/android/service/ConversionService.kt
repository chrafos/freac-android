package org.freac.android.service

import android.app.Notification
import android.app.NotificationChannel
import android.app.NotificationManager
import android.app.PendingIntent
import android.app.Service
import android.content.Context
import android.content.Intent
import android.os.Build
import android.os.IBinder
import androidx.core.app.NotificationCompat
import kotlinx.coroutines.CoroutineScope
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.Job
import kotlinx.coroutines.SupervisorJob
import kotlinx.coroutines.cancel
import kotlinx.coroutines.flow.collectLatest
import kotlinx.coroutines.launch
import org.freac.android.MainActivity
import org.freac.android.core.ConversionProgressState
import org.freac.android.core.NativeBridge

class ConversionService : Service() {
    companion object {
        private const val CHANNEL_ID = "freac_conversion_channel"
        private const val NOTIFICATION_ID = 1001
        private const val ACTION_START = "org.freac.android.action.START"
        private const val ACTION_PAUSE_RESUME = "org.freac.android.action.PAUSE_RESUME"
        private const val ACTION_STOP = "org.freac.android.action.STOP"

        fun startConversion(context: Context) {
            val intent = Intent(context, ConversionService::class.java).apply { action = ACTION_START }
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                context.startForegroundService(intent)
            } else {
                context.startService(intent)
            }
        }
    }

    private val scope = CoroutineScope(SupervisorJob() + Dispatchers.Main.immediate)
    private var observerJob: Job? = null

    override fun onCreate() {
        super.onCreate()
        ensureChannel()
    }

    override fun onStartCommand(intent: Intent?, flags: Int, startId: Int): Int {
        when (intent?.action) {
            ACTION_PAUSE_RESUME -> {
                if (NativeBridge.nativeIsConversionPaused()) NativeBridge.nativeResumeConversion()
                else NativeBridge.nativePauseConversion()
            }
            ACTION_STOP -> {
                NativeBridge.nativeStopConversion()
                stopForeground(STOP_FOREGROUND_REMOVE)
                stopSelf()
            }
            ACTION_START, null -> {
                startForeground(NOTIFICATION_ID, buildNotification(NativeBridge.conversion.value))
                observeProgress()
            }
        }
        return START_NOT_STICKY
    }

    private fun observeProgress() {
        observerJob?.cancel()
        observerJob = scope.launch {
            NativeBridge.conversion.collectLatest { state ->
                val nm = getSystemService(NotificationManager::class.java)
                if (!state.isConverting && state.totalProgressPerMille == 0) {
                    return@collectLatest
                }
                if (state.isConverting) {
                    nm.notify(NOTIFICATION_ID, buildNotification(state))
                } else {
                    stopForeground(STOP_FOREGROUND_REMOVE)
                    stopSelf()
                }
            }
        }
    }

    private fun buildNotification(state: ConversionProgressState): Notification {
        val openIntent = PendingIntent.getActivity(
            this, 0,
            Intent(this, MainActivity::class.java),
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        )

        val pauseIntent = PendingIntent.getService(
            this, 1,
            Intent(this, ConversionService::class.java).apply { action = ACTION_PAUSE_RESUME },
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        )

        val stopIntent = PendingIntent.getService(
            this, 2,
            Intent(this, ConversionService::class.java).apply { action = ACTION_STOP },
            PendingIntent.FLAG_UPDATE_CURRENT or PendingIntent.FLAG_IMMUTABLE
        )

        val percent = (state.totalProgressPerMille / 10).coerceIn(0, 100)
        val title = if (state.currentTrackLabel.isNotEmpty()) {
            "Converting: ${state.currentTrackLabel}"
        } else {
            "fre:ac Batch Conversion"
        }
        val text = "${state.decoderName} -> ${state.encoderName} ($percent%)"

        return NotificationCompat.Builder(this, CHANNEL_ID)
            .setSmallIcon(android.R.drawable.stat_sys_download)
            .setContentTitle(title)
            .setContentText(text)
            .setProgress(100, percent, false)
            .setOngoing(true)
            .setOnlyAlertOnce(true)
            .setContentIntent(openIntent)
            .addAction(0, if (state.isPaused) "Resume" else "Pause", pauseIntent)
            .addAction(0, "Stop", stopIntent)
            .build()
    }

    private fun ensureChannel() {
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
            val channel = NotificationChannel(
                CHANNEL_ID,
                "Audio Conversion",
                NotificationManager.IMPORTANCE_LOW
            ).apply {
                description = "Shows background audio conversion progress"
                setSound(null, null)
                enableVibration(false)
            }
            getSystemService(NotificationManager::class.java).createNotificationChannel(channel)
        }
    }

    override fun onBind(intent: Intent?): IBinder? = null

    override fun onDestroy() {
        observerJob?.cancel()
        scope.cancel()
        super.onDestroy()
    }
}
