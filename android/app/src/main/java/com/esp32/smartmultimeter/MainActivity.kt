package com.esp32.smartmultimeter

import android.annotation.SuppressLint
import android.content.Context
import android.content.Intent
import android.content.res.ColorStateList
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
import android.net.Uri
import android.net.wifi.WifiNetworkSpecifier
import android.os.Build
import android.os.Bundle
import android.os.VibrationEffect
import android.os.Vibrator
import android.os.VibratorManager
import android.provider.Settings
import android.speech.tts.TextToSpeech
import android.view.WindowManager
import java.util.Locale
import android.webkit.JavascriptInterface
import android.webkit.WebChromeClient
import android.webkit.WebResourceError
import android.webkit.WebResourceRequest
import android.webkit.WebSettings
import android.webkit.WebView
import android.webkit.WebViewClient
import android.widget.Button
import android.widget.EditText
import android.widget.ImageButton
import android.widget.LinearLayout
import android.widget.TextView
import android.widget.Toast
import androidx.appcompat.app.AlertDialog
import androidx.appcompat.app.AppCompatActivity
import androidx.core.content.ContextCompat
import androidx.core.view.ViewCompat
import androidx.core.view.WindowCompat
import androidx.core.view.WindowInsetsCompat
import androidx.core.view.WindowInsetsControllerCompat

class MainActivity : AppCompatActivity(), TextToSpeech.OnInitListener {

    private lateinit var rootLayout: LinearLayout
    private lateinit var webView: WebView
    private lateinit var tvWifiStatus: TextView
    private lateinit var btnConnectWifi: Button
    private lateinit var btnFullscreen: ImageButton
    private lateinit var btnCheckUpdate: ImageButton
    private lateinit var btnWifiConfig: ImageButton
    private lateinit var connectivityManager: ConnectivityManager
    private lateinit var updateManager: UpdateManager

    private var wifiCallback: ConnectivityManager.NetworkCallback? = null
    private var isWifiBound = false
    private var isFullscreen = true
    private var tts: TextToSpeech? = null
    private var ttsReady = false

    private val prefs by lazy {
        getSharedPreferences("esp32_dmm_wifi", Context.MODE_PRIVATE)
    }

    private fun getSsid(): String = prefs.getString("ssid", "ESP32-Multimeter") ?: "ESP32-Multimeter"
    private fun getPass(): String = prefs.getString("pass", "12345678") ?: "12345678"
    private fun getApiBase(): String = prefs.getString("api_base", "http://192.168.4.1") ?: "http://192.168.4.1"

    @SuppressLint("SetJavaScriptEnabled")
    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        // Keep phone screen awake while probing circuits
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON)
        WindowCompat.setDecorFitsSystemWindows(window, false)
        setContentView(R.layout.activity_main)

        isFullscreen = prefs.getBoolean("fullscreen", true)
        connectivityManager = getSystemService(Context.CONNECTIVITY_SERVICE) as ConnectivityManager
        updateManager = UpdateManager(this)
        tts = TextToSpeech(this, this)
        rootLayout = findViewById(R.id.rootLayout)
        webView = findViewById(R.id.webView)
        tvWifiStatus = findViewById(R.id.tvWifiStatus)
        btnConnectWifi = findViewById(R.id.btnConnectWifi)
        btnFullscreen = findViewById(R.id.btnFullscreen)
        btnCheckUpdate = findViewById(R.id.btnCheckUpdate)
        btnWifiConfig = findViewById(R.id.btnWifiConfig)

        ViewCompat.setOnApplyWindowInsetsListener(rootLayout) { v, windowInsets ->
            val cutout = windowInsets.getInsets(WindowInsetsCompat.Type.displayCutout())
            val sysBars = windowInsets.getInsets(WindowInsetsCompat.Type.systemBars())
            val ime = windowInsets.getInsets(WindowInsetsCompat.Type.ime())
            val topPad = if (isFullscreen) cutout.top else maxOf(sysBars.top, cutout.top)
            val leftPad = if (isFullscreen) cutout.left else maxOf(sysBars.left, cutout.left)
            val rightPad = if (isFullscreen) cutout.right else maxOf(sysBars.right, cutout.right)
            val bottomPad = maxOf(ime.bottom, if (isFullscreen) cutout.bottom else sysBars.bottom)
            v.setPadding(leftPad, topPad, rightPad, bottomPad)
            windowInsets
        }
        applyFullscreenMode()

        val settings = webView.settings
        settings.javaScriptEnabled = true
        settings.domStorageEnabled = true
        settings.allowFileAccess = true
        @Suppress("DEPRECATION")
        settings.allowUniversalAccessFromFileURLs = true
        settings.mixedContentMode = WebSettings.MIXED_CONTENT_ALWAYS_ALLOW
        settings.cacheMode = WebSettings.LOAD_NO_CACHE

        webView.webChromeClient = WebChromeClient()
        webView.webViewClient = object : WebViewClient() {
            override fun onReceivedError(
                view: WebView?,
                request: WebResourceRequest?,
                error: WebResourceError?
            ) {
                super.onReceivedError(view, request, error)
                val failedUrl = request?.url?.toString() ?: ""
                if (request?.isForMainFrame == true &&
                    failedUrl.startsWith("file://") &&
                    !failedUrl.startsWith("file:///android_asset/")
                ) {
                    updateManager.clearUiCache()
                    view?.loadUrl("file:///android_asset/index.html")
                }
            }
        }
        webView.addJavascriptInterface(AndroidBridge(), "AndroidBridge")
        loadDashboardUi()

        btnConnectWifi.setOnClickListener {
            if (isWifiBound) {
                disconnectFromEsp32Wifi()
            } else {
                connectToEsp32Wifi()
            }
        }

        btnFullscreen.setOnClickListener {
            toggleFullscreenMode()
        }

        btnCheckUpdate.setOnClickListener {
            triggerUpdateCheck(manual = true)
        }

        btnWifiConfig.setOnClickListener {
            showWifiConfigDialog()
        }

        updateStatusUi(false, "Disconnected — Tap Connect Wi-Fi")
        triggerUpdateCheck(manual = false)
    }

    private fun loadDashboardUi() {
        val cachedFile = updateManager.getActiveUiFile()
        if (cachedFile != null) {
            webView.loadUrl(Uri.fromFile(cachedFile).toString())
        } else {
            webView.loadUrl("file:///android_asset/index.html")
        }
    }

    private fun triggerUpdateCheck(manual: Boolean) {
        updateManager.checkForUpdates(
            manual = manual,
            isEsp32Bound = isWifiBound,
            connectivityManager = connectivityManager
        ) {
            if (!isWifiBound) {
                loadDashboardUi()
                Toast.makeText(this, "Dashboard UI updated automatically!", Toast.LENGTH_SHORT).show()
            } else {
                Toast.makeText(this, "Dashboard UI updated — will apply on next open.", Toast.LENGTH_SHORT).show()
            }
        }
    }

    private fun applyFullscreenMode() {
        val controller = WindowCompat.getInsetsController(window, window.decorView)
        controller.systemBarsBehavior =
            WindowInsetsControllerCompat.BEHAVIOR_SHOW_TRANSIENT_BARS_BY_SWIPE
        if (isFullscreen) {
            controller.hide(WindowInsetsCompat.Type.systemBars())
        } else {
            controller.show(WindowInsetsCompat.Type.systemBars())
        }
        ViewCompat.requestApplyInsets(rootLayout)
    }

    private fun toggleFullscreenMode() {
        isFullscreen = !isFullscreen
        prefs.edit().putBoolean("fullscreen", isFullscreen).apply()
        applyFullscreenMode()
        Toast.makeText(
            this,
            if (isFullscreen) "Full-screen ON" else "Full-screen OFF",
            Toast.LENGTH_SHORT
        ).show()
    }

    override fun onWindowFocusChanged(hasFocus: Boolean) {
        super.onWindowFocusChanged(hasFocus)
        if (hasFocus && isFullscreen) {
            applyFullscreenMode()
        }
    }

    override fun onResume() {
        super.onResume()
        updateManager.resumePendingInstallIfAllowed()
    }

    private fun updateStatusUi(connected: Boolean, message: String) {
        runOnUiThread {
            tvWifiStatus.text = message
            tvWifiStatus.setTextColor(
                ContextCompat.getColor(
                    this,
                    if (connected) R.color.dmm_green else R.color.dmm_muted
                )
            )
            btnConnectWifi.text = getString(
                if (connected) R.string.disconnect_wifi else R.string.connect_wifi
            )
            val tintColor = ContextCompat.getColor(
                this,
                if (connected) R.color.dmm_green else R.color.dmm_red
            )
            btnConnectWifi.backgroundTintList = ColorStateList.valueOf(tintColor)
        }
    }

    private fun connectToEsp32Wifi() {
        val ssid = getSsid()
        val pass = getPass()

        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.Q) {
            disconnectFromEsp32Wifi(silent = true)
            updateStatusUi(false, "Connecting to $ssid...")

            val specifier = WifiNetworkSpecifier.Builder()
                .setSsid(ssid)
                .setWpa2Passphrase(pass)
                .build()

            val request = NetworkRequest.Builder()
                .addTransportType(NetworkCapabilities.TRANSPORT_WIFI)
                .removeCapability(NetworkCapabilities.NET_CAPABILITY_INTERNET)
                .setNetworkSpecifier(specifier)
                .build()

            val callback = object : ConnectivityManager.NetworkCallback() {
                override fun onAvailable(network: Network) {
                    super.onAvailable(network)
                    connectivityManager.bindProcessToNetwork(network)
                    isWifiBound = true
                    updateStatusUi(true, "Connected: $ssid")
                }

                override fun onUnavailable() {
                    super.onUnavailable()
                    connectivityManager.bindProcessToNetwork(null)
                    isWifiBound = false
                    updateStatusUi(false, "Could not connect to $ssid")
                    runOnUiThread {
                        Toast.makeText(
                            this@MainActivity,
                            "ESP32 Wi-Fi not found or cancelled. Make sure ESP32 is powered on.",
                            Toast.LENGTH_LONG
                        ).show()
                    }
                }

                override fun onLost(network: Network) {
                    super.onLost(network)
                    connectivityManager.bindProcessToNetwork(null)
                    isWifiBound = false
                    updateStatusUi(false, "Disconnected from $ssid")
                }
            }

            wifiCallback = callback
            try {
                connectivityManager.requestNetwork(request, callback)
            } catch (e: Exception) {
                updateStatusUi(false, "Wi-Fi request failed")
                Toast.makeText(this, "Error: ${e.message}", Toast.LENGTH_SHORT).show()
            }
        } else {
            Toast.makeText(
                this,
                "Please connect to \"$ssid\" (pass: $pass) in Wi-Fi settings, then return here.",
                Toast.LENGTH_LONG
            ).show()
            startActivity(Intent(Settings.ACTION_WIFI_SETTINGS))
        }
    }

    private fun disconnectFromEsp32Wifi(silent: Boolean = false) {
        wifiCallback?.let {
            try {
                connectivityManager.unregisterNetworkCallback(it)
            } catch (_: Exception) {
            }
        }
        wifiCallback = null
        connectivityManager.bindProcessToNetwork(null)
        isWifiBound = false
        if (!silent) {
            updateStatusUi(false, "Disconnected")
        }
    }

    private fun showWifiConfigDialog() {
        val pad = (16 * resources.displayMetrics.density).toInt()
        val container = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL
            setPadding(pad, pad / 2, pad, 0)
        }

        val etSsid = EditText(this).apply {
            hint = "Wi-Fi SSID (e.g. ESP32-Multimeter)"
            setText(getSsid())
        }
        val etPass = EditText(this).apply {
            hint = "Wi-Fi Password (min 8 chars)"
            setText(getPass())
        }
        val etBase = EditText(this).apply {
            hint = "ESP32 URL (e.g. http://192.168.4.1)"
            setText(getApiBase())
        }

        val uiSourceLabel = if (updateManager.isUsingSyncedUi()) "Auto-Synced" else "Bundled"
        val tvVersionInfo = TextView(this).apply {
            text = "App v${BuildConfig.VERSION_NAME} (code ${BuildConfig.VERSION_CODE}) • UI: $uiSourceLabel"
            textSize = 12f
            setTextColor(ContextCompat.getColor(this@MainActivity, R.color.dmm_muted))
            setPadding(0, pad / 2, 0, pad / 4)
        }

        container.addView(etSsid)
        container.addView(etPass)
        container.addView(etBase)
        container.addView(tvVersionInfo)

        val dialogRef = arrayOfNulls<AlertDialog>(1)
        if (updateManager.isUsingSyncedUi()) {
            val btnResetUi = Button(this).apply {
                text = "Reset Synced UI"
                isAllCaps = false
                setOnClickListener {
                    updateManager.clearUiCache()
                    loadDashboardUi()
                    Toast.makeText(this@MainActivity, "Reverted to bundled UI.", Toast.LENGTH_SHORT).show()
                    dialogRef[0]?.dismiss()
                }
            }
            container.addView(btnResetUi)
        }

        val dialog = AlertDialog.Builder(this)
            .setTitle("ESP32 Wi-Fi Settings")
            .setView(container)
            .setNegativeButton("Cancel", null)
            .setNeutralButton("Phone Wi-Fi") { _, _ ->
                startActivity(Intent(Settings.ACTION_WIFI_SETTINGS))
            }
            .setPositiveButton("Save") { _, _ ->
                val cleanBase = etBase.text.toString().trim().trimEnd('/').ifEmpty { "http://192.168.4.1" }
                prefs.edit()
                    .putString("ssid", etSsid.text.toString().trim().ifEmpty { "ESP32-Multimeter" })
                    .putString("pass", etPass.text.toString().trim().ifEmpty { "12345678" })
                    .putString("api_base", cleanBase)
                    .apply()
                loadDashboardUi()
                Toast.makeText(this, "Saved! Tap Connect Wi-Fi.", Toast.LENGTH_SHORT).show()
            }
            .create()
        dialogRef[0] = dialog
        dialog.show()
    }

    private fun triggerVibration(ms: Long) {
        val duration = ms.coerceIn(20L, 500L)
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.S) {
            val vm = getSystemService(Context.VIBRATOR_MANAGER_SERVICE) as VibratorManager
            vm.defaultVibrator.vibrate(
                VibrationEffect.createOneShot(duration, VibrationEffect.DEFAULT_AMPLITUDE)
            )
        } else {
            @Suppress("DEPRECATION")
            val vib = getSystemService(Context.VIBRATOR_SERVICE) as Vibrator
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                vib.vibrate(
                    VibrationEffect.createOneShot(duration, VibrationEffect.DEFAULT_AMPLITUDE)
                )
            } else {
                @Suppress("DEPRECATION")
                vib.vibrate(duration)
            }
        }
    }

    override fun onInit(status: Int) {
        if (status == TextToSpeech.SUCCESS) {
            tts?.language = Locale.US
            ttsReady = true
        }
    }

    private fun speakAloud(text: String) {
        if (!ttsReady || text.isBlank()) return
        tts?.speak(text, TextToSpeech.QUEUE_FLUSH, null, "dmm_readout")
    }

    private fun shareCsvContent(filename: String, content: String) {
        val intent = Intent(Intent.ACTION_SEND).apply {
            type = "text/plain"
            putExtra(Intent.EXTRA_SUBJECT, filename)
            putExtra(Intent.EXTRA_TEXT, content)
        }
        startActivity(Intent.createChooser(intent, "Export CSV ($filename)"))
    }

    inner class AndroidBridge {
        @JavascriptInterface
        fun vibrate(ms: Long) {
            triggerVibration(ms)
        }

        @JavascriptInterface
        fun connectWifi() {
            runOnUiThread { connectToEsp32Wifi() }
        }

        @JavascriptInterface
        fun getApiBase(): String {
            return this@MainActivity.getApiBase()
        }

        @JavascriptInterface
        fun speak(text: String) {
            runOnUiThread { speakAloud(text) }
        }

        @JavascriptInterface
        fun shareCsv(filename: String, content: String) {
            runOnUiThread { shareCsvContent(filename, content) }
        }

        @JavascriptInterface
        fun checkForUpdates() {
            runOnUiThread { triggerUpdateCheck(manual = true) }
        }

        @JavascriptInterface
        fun getAppVersion(): String {
            return BuildConfig.VERSION_NAME
        }

        @JavascriptInterface
        fun toggleFullscreen() {
            runOnUiThread { toggleFullscreenMode() }
        }
    }

    override fun onDestroy() {
        updateManager.shutdown()
        disconnectFromEsp32Wifi(silent = true)
        tts?.stop()
        tts?.shutdown()
        tts = null
        webView.destroy()
        super.onDestroy()
    }
}
