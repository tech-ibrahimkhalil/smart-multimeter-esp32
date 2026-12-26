# ESP32 Smart Multimeter — Android App (`.apk`)

A native Android wrapper app built in Kotlin with:
- **Built-in "Connect Wi-Fi" button** (`WifiNetworkSpecifier` + `bindProcessToNetwork()` on Android 10+) — connects straight to `ESP32-Multimeter` even with no internet, without turning off mobile data.
- **Bundled offline UI** — opens instantly even before connecting to Wi-Fi.
- **Keep Screen On** while probing circuits.
- **Continuity Vibration + Phone Beep** via `AndroidBridge`.
- **Custom Wi-Fi Settings (`⚙`)** if you ever change the SSID, password, or IP in `config.h`.

---

## Option 1: Build `.apk` Free in ~3 Minutes with GitHub Actions (No Android Studio Needed!)

1. Create a new repository on GitHub (public or private).
2. Upload the entire **`MultimeterProject`** folder contents to that repo (make sure both **`android/`** and **`.github/workflows/build-apk.yml`** are at the root of the repo).
3. Open the **Actions** tab on GitHub.
4. Click **Build ESP32 Multimeter APK** → **Run workflow** (or wait for the automatic push build).
5. When it turns green, click the finished run → under **Artifacts**, download **`ESP32-Multimeter-APK`** (unzip it to get **`ESP32-Multimeter.apk`**).
6. Copy `ESP32-Multimeter.apk` to your Android phone, install it, and tap **Connect Wi-Fi**!

---

## Option 2: Build Locally with Android Studio

1. Open **Android Studio** → **Open** → select `MultimeterProject/android`.
2. Let Gradle sync finish (uses JDK 17, `compileSdk = 34`, `minSdk = 24`).
3. Click **Build → Build Bundle(s) / APK(s) → Build APK(s)**.
4. Find the output at: `android/app/build/outputs/apk/debug/app-debug.apk`.
