package com.esp32.smartmultimeter

import android.annotation.SuppressLint
import android.content.Context
import android.content.Intent
import android.content.res.ColorStateList
import android.net.ConnectivityManager
import android.net.Network
import android.net.NetworkCapabilities
import android.net.NetworkRequest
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

class MainActivity : AppCompatActivity(), TextToSpeech.OnInitListener {

    private lateinit var webView: WebView
    private lateinit var tvWifiStatus: TextView
    private lateinit var btnConnectWifi: Button
    private lateinit var btnWifiConfig: ImageButton
    private lateinit var connectivityManager: ConnectivityManager

    private var wifiCallback: ConnectivityManager.NetworkCallback? = null
    private var isWifiBound = false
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
        setContentView(R.layout.activity_main)

        connectivityManager = getSystemService(Context.CONNECTIVITY_SERVICE) as ConnectivityManager
        tts = TextToSpeech(this, this)
        webView = findViewById(R.id.webView)
        tvWifiStatus = findViewById(R.id.tvWifiStatus)
        btnConnectWifi = findViewById(R.id.btnConnectWifi)
        btnWifiConfig = findViewById(R.id.btnWifiConfig)

        val settings = webView.settings
        settings.javaScriptEnabled = true
        settings.domStorageEnabled = true
        settings.allowFileAccess = true
        @Suppress("DEPRECATION")
        settings.allowUniversalAccessFromFileURLs = true
        settings.mixedContentMode = WebSettings.MIXED_CONTENT_ALWAYS_ALLOW
        settings.cacheMode = WebSettings.LOAD_NO_CACHE

        webView.webChromeClient = WebChromeClient()
        webView.webViewClient = WebViewClient()
        webView.addJavascriptInterface(AndroidBridge(), "AndroidBridge")
        webView.loadUrl("file:///android_asset/index.html")

        btnConnectWifi.setOnClickListener {
            if (isWifiBound) {
                disconnectFromEsp32Wifi()
            } else {
                connectToEsp32Wifi()
            }
        }

        btnWifiConfig.setOnClickListener {
            showWifiConfigDialog()
        }

        updateStatusUi(false, "Disconnected — Tap Connect Wi-Fi")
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

        container.addView(etSsid)
        container.addView(etPass)
        container.addView(etBase)

        AlertDialog.Builder(this)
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
                webView.loadUrl("file:///android_asset/index.html")
                Toast.makeText(this, "Saved! Tap Connect Wi-Fi.", Toast.LENGTH_SHORT).show()
            }
            .show()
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
    }

    override fun onDestroy() {
        disconnectFromEsp32Wifi(silent = true)
        tts?.stop()
        tts?.shutdown()
        tts = null
        webView.destroy()
        super.onDestroy()
    }
}
