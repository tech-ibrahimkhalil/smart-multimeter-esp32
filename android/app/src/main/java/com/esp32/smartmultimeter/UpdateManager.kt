package com.esp32.smartmultimeter

import android.content.Context
import android.content.Intent
import android.net.ConnectivityManager
import android.net.NetworkCapabilities
import android.net.Uri
import android.os.Build
import android.provider.Settings
import android.widget.LinearLayout
import android.widget.ProgressBar
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AlertDialog
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.FileProvider
import org.json.JSONObject
import java.io.File
import java.io.FileInputStream
import java.io.FileOutputStream
import java.io.InputStream
import java.net.HttpURLConnection
import java.net.URL
import java.security.MessageDigest
import java.util.Locale
import java.util.concurrent.Executors

data class RemoteReleaseInfo(
    val versionCode: Int,
    val versionName: String,
    val apkUrl: String,
    val apkSha256: String,
    val uiUrl: String,
    val uiSha256: String,
    val notes: String
)

class UpdateManager(private val activity: AppCompatActivity) {

    companion object {
        const val MANIFEST_URL =
            "https://github.com/tech-ibrahimkhalil/smart-multimeter-esp32/releases/latest/download/version.json"
        private const val PREFS_NAME = "esp32_dmm_updates"
        private const val KEY_CACHED_UI_SHA = "cached_ui_sha256"
        private const val KEY_CACHED_UI_APP_VER = "cached_ui_app_version"
        private const val KEY_LAST_CHECK_MS = "last_check_ms"
        private const val MAX_REDIRECTS = 5
    }

    private val prefs by lazy {
        activity.getSharedPreferences(PREFS_NAME, Context.MODE_PRIVATE)
    }

    private val executor = Executors.newSingleThreadExecutor()
    private val uiCacheDir = File(activity.filesDir, "ui_cache")
    private val uiCacheFile = File(uiCacheDir, "index.html")

    @Volatile
    private var isChecking = false

    @Volatile
    private var pendingInstallApk: File? = null

    fun getActiveUiFile(): File? {
        if (!uiCacheFile.exists()) return null
        val savedAppVer = prefs.getInt(KEY_CACHED_UI_APP_VER, -1)
        return if (uiCacheFile.length() > 1000L && savedAppVer == BuildConfig.VERSION_CODE) {
            uiCacheFile
        } else {
            // Invalidate stale cached UI from an older APK version
            clearUiCache()
            null
        }
    }

    fun clearUiCache() {
        try {
            if (uiCacheFile.exists()) uiCacheFile.delete()
            val tmp = File(uiCacheDir, "index.html.tmp")
            if (tmp.exists()) tmp.delete()
        } catch (_: Exception) {
        }
        prefs.edit()
            .remove(KEY_CACHED_UI_SHA)
            .remove(KEY_CACHED_UI_APP_VER)
            .apply()
    }

    fun isUsingSyncedUi(): Boolean = getActiveUiFile() != null

    private fun getCurrentActiveUiSha256(): String {
        return try {
            val active = getActiveUiFile()
            if (active != null) {
                FileInputStream(active).use { computeSha256(it) }
            } else {
                activity.assets.open("index.html").use { computeSha256(it) }
            }
        } catch (_: Exception) {
            ""
        }
    }

    private fun computeSha256(input: InputStream): String {
        val digest = MessageDigest.getInstance("SHA-256")
        val buf = ByteArray(8192)
        while (true) {
            val read = input.read(buf)
            if (read <= 0) break
            digest.update(buf, 0, read)
        }
        return digest.digest().joinToString("") { "%02x".format(it) }
    }

    private fun hasValidatedInternet(connectivityManager: ConnectivityManager): Boolean {
        val network = connectivityManager.activeNetwork ?: return false
        val caps = connectivityManager.getNetworkCapabilities(network) ?: return false
        return caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET) &&
            caps.hasCapability(NetworkCapabilities.NET_CAPABILITY_VALIDATED)
    }

    private fun openUrlFollowingRedirects(
        urlStr: String,
        connectTimeoutMs: Int = 10000,
        readTimeoutMs: Int = 15000
    ): HttpURLConnection {
        var currentUrl = urlStr
        repeat(MAX_REDIRECTS) {
            val conn = (URL(currentUrl).openConnection() as HttpURLConnection).apply {
                instanceFollowRedirects = false
                connectTimeout = connectTimeoutMs
                readTimeout = readTimeoutMs
                setRequestProperty("User-Agent", "ESP32-Smart-DMM/${BuildConfig.VERSION_NAME}")
                setRequestProperty("Accept", "*/*")
                setRequestProperty("Cache-Control", "no-cache")
            }
            val code = conn.responseCode
            if (code in listOf(301, 302, 303, 307, 308)) {
                val location = conn.getHeaderField("Location")
                conn.disconnect()
                if (location.isNullOrBlank()) {
                    throw IllegalStateException("Redirect missing Location header (HTTP $code)")
                }
                currentUrl = URL(URL(currentUrl), location).toString()
            } else if (code in 200..299) {
                return conn
            } else {
                conn.disconnect()
                throw IllegalStateException("HTTP $code")
            }
        }
        throw IllegalStateException("Too many redirects")
    }

    fun checkForUpdates(
        manual: Boolean,
        isEsp32Bound: Boolean,
        connectivityManager: ConnectivityManager,
        onUiUpdated: () -> Unit
    ) {
        if (isEsp32Bound) {
            if (manual) {
                showToast("Disconnect ESP32 Wi-Fi first to check GitHub updates (needs internet).")
            }
            return
        }
        if (!hasValidatedInternet(connectivityManager)) {
            if (manual) {
                showToast("No internet connection.")
            }
            return
        }
        if (isChecking) {
            if (manual) showToast("Already checking for updates...")
            return
        }
        isChecking = true
        if (manual) showToast("Checking GitHub for updates...")

        executor.execute {
            try {
                val conn = openUrlFollowingRedirects(MANIFEST_URL)
                val body = try {
                    conn.inputStream.bufferedReader(Charsets.UTF_8).use { it.readText() }
                } finally {
                    conn.disconnect()
                }

                val json = JSONObject(body)
                val remote = RemoteReleaseInfo(
                    versionCode = json.optInt("versionCode", 0),
                    versionName = json.optString("versionName", ""),
                    apkUrl = json.optString("apkUrl", ""),
                    apkSha256 = json.optString("apkSha256", "").trim().lowercase(Locale.US),
                    uiUrl = json.optString("uiUrl", ""),
                    uiSha256 = json.optString("uiSha256", "").trim().lowercase(Locale.US),
                    notes = json.optString("notes", "").trim()
                )
                prefs.edit().putLong(KEY_LAST_CHECK_MS, System.currentTimeMillis()).apply()

                var uiSyncedNow = false
                if (remote.uiUrl.isNotBlank() && remote.uiSha256.length == 64) {
                    val localSha = getCurrentActiveUiSha256().lowercase(Locale.US)
                    if (remote.uiSha256 != localSha) {
                        uiSyncedNow = downloadAndCacheUi(remote.uiUrl, remote.uiSha256)
                        if (uiSyncedNow) {
                            activity.runOnUiThread {
                                if (!activity.isFinishing && !activity.isDestroyed) {
                                    onUiUpdated()
                                }
                            }
                        }
                    }
                }

                val hasNewerApk = remote.versionCode > BuildConfig.VERSION_CODE && remote.apkUrl.isNotBlank()
                if (hasNewerApk) {
                    activity.runOnUiThread { showUpdateDialog(remote) }
                } else if (manual) {
                    if (uiSyncedNow) {
                        showToast("UI synced silently! App v${BuildConfig.VERSION_NAME} is up to date.")
                    } else {
                        showToast("Already up to date (v${BuildConfig.VERSION_NAME})")
                    }
                }
            } catch (e: Exception) {
                if (manual) {
                    val msg = e.message?.take(60) ?: "Network error"
                    showToast("Update check failed: $msg")
                }
            } finally {
                isChecking = false
            }
        }
    }

    private fun downloadAndCacheUi(uiUrl: String, expectedSha256: String): Boolean {
        if (!uiCacheDir.exists()) uiCacheDir.mkdirs()
        val tmpFile = File(uiCacheDir, "index.html.tmp")
        return try {
            val conn = openUrlFollowingRedirects(uiUrl, connectTimeoutMs = 10000, readTimeoutMs = 20000)
            try {
                val digest = MessageDigest.getInstance("SHA-256")
                conn.inputStream.use { input ->
                    FileOutputStream(tmpFile).use { output ->
                        val buf = ByteArray(8192)
                        while (true) {
                            val read = input.read(buf)
                            if (read <= 0) break
                            digest.update(buf, 0, read)
                            output.write(buf, 0, read)
                        }
                    }
                }
                val actualSha = digest.digest().joinToString("") { "%02x".format(it) }
                if (!actualSha.equals(expectedSha256, ignoreCase = true)) {
                    tmpFile.delete()
                    return false
                }
                val content = tmpFile.readText(Charsets.UTF_8)
                val looksHtml = content.contains("<!doctype html", ignoreCase = true) &&
                    content.contains("</html>", ignoreCase = true)
                if (!looksHtml) {
                    tmpFile.delete()
                    return false
                }
                if (uiCacheFile.exists()) uiCacheFile.delete()
                if (!tmpFile.renameTo(uiCacheFile)) {
                    tmpFile.copyTo(uiCacheFile, overwrite = true)
                    tmpFile.delete()
                }
                prefs.edit()
                    .putString(KEY_CACHED_UI_SHA, actualSha)
                    .putInt(KEY_CACHED_UI_APP_VER, BuildConfig.VERSION_CODE)
                    .apply()
                true
            } finally {
                conn.disconnect()
            }
        } catch (_: Exception) {
            try {
                if (tmpFile.exists()) tmpFile.delete()
            } catch (_: Exception) {
            }
            false
        }
    }

    private fun showUpdateDialog(info: RemoteReleaseInfo) {
        if (activity.isFinishing || activity.isDestroyed) return
        val versionLabel = info.versionName.ifBlank { info.versionCode.toString() }
        val details = buildString {
            append("Current: v${BuildConfig.VERSION_NAME} (code ${BuildConfig.VERSION_CODE})\n")
            append("Latest: v$versionLabel (code ${info.versionCode})")
            if (info.notes.isNotBlank()) {
                append("\n\nWhat's new:\n${info.notes}")
            }
        }

        AlertDialog.Builder(activity)
            .setTitle("Update Available (v$versionLabel)")
            .setMessage(details)
            .setNegativeButton("Later", null)
            .setPositiveButton("Update Now") { _, _ ->
                downloadAndInstallApk(info)
            }
            .show()
    }

    private fun formatBytes(bytes: Long): String {
        return if (bytes >= 1024 * 1024) {
            String.format(Locale.US, "%.2f MB", bytes / (1024.0 * 1024.0))
        } else {
            String.format(Locale.US, "%.0f KB", bytes / 1024.0)
        }
    }

    private fun downloadAndInstallApk(info: RemoteReleaseInfo) {
        if (activity.isFinishing || activity.isDestroyed) return
        val versionLabel = info.versionName.ifBlank { info.versionCode.toString() }

        val pad = (20 * activity.resources.displayMetrics.density).toInt()
        val layout = LinearLayout(activity).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(pad, pad / 2, pad, pad / 2)
        }
        val tvStatus = TextView(activity).apply {
            text = "Downloading v$versionLabel..."
        }
        val progressBar = ProgressBar(activity, null, android.R.attr.progressBarStyleHorizontal).apply {
            max = 100
            progress = 0
            isIndeterminate = true
            val lp = LinearLayout.LayoutParams(
                LinearLayout.LayoutParams.MATCH_PARENT,
                LinearLayout.LayoutParams.WRAP_CONTENT
            ).apply {
                topMargin = pad / 2
            }
            layoutParams = lp
        }
        layout.addView(tvStatus)
        layout.addView(progressBar)

        val dialog = AlertDialog.Builder(activity)
            .setTitle("Downloading Update")
            .setView(layout)
            .setCancelable(false)
            .create()
        dialog.show()

        executor.execute {
            val updatesDir = File(activity.cacheDir, "updates")
            if (!updatesDir.exists()) updatesDir.mkdirs()
            val apkFile = File(updatesDir, "ESP32-Multimeter.apk")
            if (apkFile.exists()) apkFile.delete()

            try {
                val conn = openUrlFollowingRedirects(info.apkUrl, connectTimeoutMs = 12000, readTimeoutMs = 30000)
                try {
                    val totalBytes = conn.contentLengthLong
                    val digest = MessageDigest.getInstance("SHA-256")
                    var downloaded = 0L
                    var lastUiUpdate = 0L

                    conn.inputStream.use { input ->
                        FileOutputStream(apkFile).use { output ->
                            val buf = ByteArray(16384)
                            while (true) {
                                val read = input.read(buf)
                                if (read <= 0) break
                                digest.update(buf, 0, read)
                                output.write(buf, 0, read)
                                downloaded += read

                                val now = System.currentTimeMillis()
                                if (now - lastUiUpdate > 120L) {
                                    lastUiUpdate = now
                                    val snap = downloaded
                                    activity.runOnUiThread {
                                        if (!activity.isFinishing && !activity.isDestroyed) {
                                            if (totalBytes > 0L) {
                                                val pct = ((snap * 100L) / totalBytes).toInt().coerceIn(0, 100)
                                                progressBar.isIndeterminate = false
                                                progressBar.progress = pct
                                                tvStatus.text = "Downloading v$versionLabel... $pct% (${formatBytes(snap)} / ${formatBytes(totalBytes)})"
                                            } else {
                                                progressBar.isIndeterminate = true
                                                tvStatus.text = "Downloading v$versionLabel... ${formatBytes(snap)}"
                                            }
                                        }
                                    }
                                }
                            }
                        }
                    }

                    val actualSha = digest.digest().joinToString("") { "%02x".format(it) }
                    if (info.apkSha256.length == 64 && !actualSha.equals(info.apkSha256, ignoreCase = true)) {
                        apkFile.delete()
                        activity.runOnUiThread {
                            safeDismiss(dialog)
                            showToast("Download verification failed (SHA-256 mismatch). Try again.")
                        }
                        return@execute
                    }

                    activity.runOnUiThread {
                        safeDismiss(dialog)
                        if (!activity.isFinishing && !activity.isDestroyed) {
                            installApk(apkFile)
                        }
                    }
                } finally {
                    conn.disconnect()
                }
            } catch (e: Exception) {
                try {
                    if (apkFile.exists()) apkFile.delete()
                } catch (_: Exception) {
                }
                activity.runOnUiThread {
                    safeDismiss(dialog)
                    val msg = e.message?.take(60) ?: "Network error"
                    showToast("Download failed: $msg")
                }
            }
        }
    }

    private fun installApk(apkFile: File) {
        if (!apkFile.exists()) return
        pendingInstallApk = apkFile

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O &&
            !activity.packageManager.canRequestPackageInstalls()
        ) {
            AlertDialog.Builder(activity)
                .setTitle("Allow App Updates")
                .setMessage("Allow 'Install unknown apps' for ESP32 DMM, then press Back to continue update.")
                .setNegativeButton("Cancel") { _, _ ->
                    pendingInstallApk = null
                }
                .setPositiveButton("Open Settings") { _, _ ->
                    val intent = Intent(
                        Settings.ACTION_MANAGE_UNKNOWN_APP_SOURCES,
                        Uri.parse("package:${activity.packageName}")
                    )
                    activity.startActivity(intent)
                }
                .show()
            return
        }

        launchInstaller(apkFile)
    }

    fun resumePendingInstallIfAllowed() {
        val apk = pendingInstallApk ?: return
        if (!apk.exists()) {
            pendingInstallApk = null
            return
        }
        if (Build.VERSION.SDK_INT < Build.VERSION_CODES.O ||
            activity.packageManager.canRequestPackageInstalls()
        ) {
            launchInstaller(apk)
        }
    }

    private fun launchInstaller(apkFile: File) {
        pendingInstallApk = null
        try {
            val uri = FileProvider.getUriForFile(
                activity,
                "${BuildConfig.APPLICATION_ID}.fileprovider",
                apkFile
            )
            val intent = Intent(Intent.ACTION_VIEW).apply {
                setDataAndType(uri, "application/vnd.android.package-archive")
                addFlags(Intent.FLAG_GRANT_READ_URI_PERMISSION or Intent.FLAG_ACTIVITY_NEW_TASK)
            }
            activity.startActivity(intent)
        } catch (e: Exception) {
            showToast("Could not open installer: ${e.message?.take(50) ?: "Error"}")
        }
    }

    private fun safeDismiss(dialog: AlertDialog) {
        try {
            if (dialog.isShowing && !activity.isFinishing && !activity.isDestroyed) {
                dialog.dismiss()
            }
        } catch (_: Exception) {
        }
    }

    private fun showToast(message: String) {
        activity.runOnUiThread {
            if (!activity.isFinishing && !activity.isDestroyed) {
                Toast.makeText(activity, message, Toast.LENGTH_SHORT).show()
            }
        }
    }

    fun shutdown() {
        executor.shutdownNow()
    }
}
