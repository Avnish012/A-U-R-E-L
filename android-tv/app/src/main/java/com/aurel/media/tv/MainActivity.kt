package com.aurel.media.tv

import android.app.Activity
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.graphics.Color
import android.view.Gravity
import android.view.View
import android.view.KeyEvent
import android.widget.*
import androidx.media3.exoplayer.ExoPlayer
import androidx.media3.datasource.DefaultHttpDataSource
import androidx.media3.exoplayer.source.DefaultMediaSourceFactory
import androidx.media3.common.MediaItem
import androidx.media3.common.Player
import androidx.media3.ui.PlayerView
import androidx.security.crypto.EncryptedSharedPreferences
import androidx.security.crypto.MasterKey
import org.json.JSONArray
import org.json.JSONObject
import java.net.HttpURLConnection
import java.net.URL
import java.net.URLEncoder
import java.util.concurrent.Executors

class MainActivity : Activity() {
    private val executor = Executors.newSingleThreadExecutor()
    private val mainHandler = Handler(Looper.getMainLooper())
    private var progressTask: Runnable? = null
    private var activeLibrary = ""
    private var activeFile = ""
    private var base = ""
    private var token = ""
    private var player: ExoPlayer? = null
    private var pairExpiryTask: Runnable? = null
    private lateinit var root: LinearLayout
    private lateinit var status: TextView
    private lateinit var serverField: EditText
    private lateinit var userField: EditText
    private lateinit var passField: EditText
    private lateinit var codeField: EditText

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        val prefs = securePreferences()
        base = prefs.getString("server", "") ?: ""
        token = prefs.getString("token", "") ?: ""
        if (base.isNotBlank() && token.isNotBlank()) {
            screen("Reconnexion à AUREL ID…")
            request("GET", "/api/auth/me") { code, _ ->
                if (code in 200..299) loadLibraries() else {
                    clearCredentials()
                    showConnect()
                }
            }
        } else {
            showConnect()
        }
    }

    private fun securePreferences() = EncryptedSharedPreferences.create(
        this,
        "aurel_secure_preferences",
        MasterKey.Builder(this).setKeyScheme(MasterKey.KeyScheme.AES256_GCM).build(),
        EncryptedSharedPreferences.PrefKeyEncryptionScheme.AES256_SIV,
        EncryptedSharedPreferences.PrefValueEncryptionScheme.AES256_GCM
    )

    private fun saveCredentials() {
        securePreferences().edit().putString("server", base).putString("token", token).apply()
    }

    private fun clearCredentials() {
        securePreferences().edit().remove("server").remove("token").apply()
        base = ""
        token = ""
    }

    private fun dp(value: Int) = (value * resources.displayMetrics.density).toInt()
    private fun label(value: String, size: Float = 18f): TextView = TextView(this).apply {
        text = value; textSize = size; setTextColor(Color.WHITE); setPadding(dp(8), dp(8), dp(8), dp(8))
    }
    private fun field(hintText: String, secret: Boolean = false): EditText = EditText(this).apply {
        hint = hintText; textSize = 18f; setSingleLine(true); setTextColor(Color.WHITE); setHintTextColor(0xffaaa7b5.toInt())
        setBackgroundColor(0xff24232c.toInt()); setPadding(dp(14), dp(8), dp(14), dp(8))
        if (secret) inputType = 129
    }
    private fun button(textValue: String, action: () -> Unit): Button = Button(this).apply {
        text = textValue; isFocusable = true; setOnClickListener { action() }
    }
    private fun screen(title: String) {
        root = LinearLayout(this).apply {
            orientation = LinearLayout.VERTICAL; setPadding(dp(36), dp(24), dp(36), dp(24)); setBackgroundColor(0xff09090d.toInt())
        }
        root.addView(label("AUREL", 30f))
        root.addView(label(title, 24f))
        status = label(""); root.addView(status)
        setContentView(root)
    }
    private fun showConnect() {
        screen("Connecter votre serveur privé")
        serverField = field("Adresse du serveur, ex. http://192.168.1.10:8096")
        userField = field("Identifiant AUREL ID")
        passField = field("Mot de passe", true)
        codeField = field("Ou code de jumelage à 6 chiffres")
        root.addView(serverField); root.addView(userField); root.addView(passField); root.addView(codeField)
        root.addView(button("Se connecter", ::login))
        root.addView(button("Jumeler avec un code", ::claimCode))
        status.text = "Le serveur doit être allumé et joignable sur le réseau privé."
    }
    private fun normalizedServer(): String = serverField.text.toString().trim().trimEnd('/')

    private fun login() {
        base = normalizedServer()
        if (base.isBlank()) { status.text = "Saisissez l'adresse du serveur."; return }
        request("POST", "/api/auth/login", JSONObject().put("username", userField.text.toString()).put("password", passField.text.toString()).put("deviceName", android.os.Build.MODEL).put("deviceType", "android-tv"), false) { _, result ->
            token = result.optString("token")
            if (token.isBlank()) status.text = result.optString("error", "Connexion impossible.") else { saveCredentials(); loadLibraries() }
        }
    }
    private fun claimCode() {
        base = normalizedServer()
        val code = codeField.text.toString().filter { it.isDigit() }
        if (base.isBlank() || code.length != 6) { status.text = "Saisissez le serveur et le code à six chiffres."; return }
        request("POST", "/api/auth/pair/claim", JSONObject().put("code", code).put("deviceName", android.os.Build.MODEL).put("deviceType", "android-tv"), false) { _, result ->
            token = result.optString("token")
            if (token.isBlank()) status.text = result.optString("error", "Jumelage impossible.") else { saveCredentials(); loadLibraries() }
        }
    }
    private fun request(method: String, route: String, data: JSONObject? = null, authenticated: Boolean = true, done: (Int, JSONObject) -> Unit) {
        status.text = "Connexion au serveur…"
        executor.execute {
            var code = 0
            val result = try {
                val conn = (URL(base + route).openConnection() as HttpURLConnection).apply {
                    requestMethod = method; connectTimeout = 8000; readTimeout = 15000
                    setRequestProperty("Accept", "application/json")
                    if (authenticated && token.isNotBlank()) setRequestProperty("Authorization", "Bearer $token")
                    if (data != null) { doOutput = true; setRequestProperty("Content-Type", "application/json"); outputStream.use { it.write(data.toString().toByteArray()) } }
                }
                code = conn.responseCode
                val stream = if (code in 200..299) conn.inputStream else conn.errorStream
                val body = stream?.bufferedReader()?.use { it.readText() } ?: "{}"
                conn.disconnect(); JSONObject(body)
            } catch (e: Exception) { JSONObject().put("error", e.message ?: "Serveur inaccessible.") }
            runOnUiThread { done(code, result) }
        }
    }
    private fun loadLibraries() {
        request("GET", "/api/libraries") { code, result ->
            if (code !in 200..299) { status.text = result.optString("error", "Chargement impossible."); return@request }
            showLibraries(result.optJSONArray("libraries") ?: JSONArray())
        }
    }
    private fun showLibraries(libraries: JSONArray) {
        screen("Votre médiathèque")
        status.text = "Compte AUREL ID connecté"
        val scroll = ScrollView(this)
        val list = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        for (i in 0 until libraries.length()) {
            val lib = libraries.optJSONObject(i) ?: continue
            list.addView(button(lib.optString("name", "Bibliothèque")) { loadItems(lib.optString("id"), lib.optString("name")) })
        }
        scroll.addView(list); root.addView(scroll)
        root.addView(button("Générer un code pour un autre téléviseur", ::generatePairCode))
        root.addView(button("Gérer les appareils connectés", ::loadDevices))
        root.addView(button("Déconnexion", ::logout))
    }
    private fun generatePairCode() {
        request("POST", "/api/auth/pair/create", JSONObject()) { code, result ->
            if (code !in 200..299) {
                status.text = result.optString("error", "Création du code impossible.")
                return@request
            }
            showPairCode(result.optString("code"), result.optInt("expiresInSeconds", 300))
        }
    }

    private fun showPairCode(code: String, seconds: Int) {
        stopPairCountdown()
        screen("Jumeler un autre appareil")
        root.addView(label("Sur le nouvel appareil, choisissez « Jumeler avec un code » puis saisissez :", 18f))
        val codeView = label(code, 48f).apply {
            gravity = Gravity.CENTER
            setTextColor(0xffc9a7ff.toInt())
            setPadding(dp(12), dp(22), dp(12), dp(22))
            letterSpacing = 0.22f
        }
        root.addView(codeView, LinearLayout.LayoutParams(-1, dp(110)))
        val countdown = label("", 20f).apply { gravity = Gravity.CENTER }
        root.addView(countdown)
        root.addView(label("Ce code est à usage unique. Ne le partagez qu'avec un appareil que vous autorisez.", 15f))
        val deadline = System.currentTimeMillis() + seconds.coerceAtLeast(1) * 1000L
        val task = object : Runnable {
            override fun run() {
                val left = ((deadline - System.currentTimeMillis()).coerceAtLeast(0L) + 999L) / 1000L
                countdown.text = if (left > 0) "Expiration dans %02d:%02d".format(left / 60, left % 60) else "Code expiré — générez-en un nouveau."
                if (left > 0) mainHandler.postDelayed(this, 1000L)
            }
        }
        pairExpiryTask = task
        task.run()
        root.addView(button("Générer un nouveau code", ::generatePairCode))
        root.addView(button("Retour à ma médiathèque") {
            stopPairCountdown()
            loadLibraries()
        })
    }

    private fun stopPairCountdown() {
        pairExpiryTask?.let { mainHandler.removeCallbacks(it) }
        pairExpiryTask = null
    }

    private fun loadDevices() {
        request("GET", "/api/auth/devices") { code, result ->
            if (code !in 200..299) { status.text = result.optString("error", "Liste indisponible."); return@request }
            showDevices(result.optJSONArray("devices") ?: JSONArray())
        }
    }
    private fun showDevices(devices: JSONArray) {
        screen("Appareils autorisés")
        val scroll = ScrollView(this)
        val list = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        for (i in 0 until devices.length()) {
            val device = devices.optJSONObject(i) ?: continue
            val id = device.optString("deviceId")
            val name = device.optString("name", "Appareil AUREL")
            val current = device.optBoolean("current")
            list.addView(label(name + if (current) " (cet appareil)" else ""))
            if (!current) list.addView(button("Révoquer cet appareil") {
                request("DELETE", "/api/auth/devices/" + URLEncoder.encode(id, "UTF-8")) { code, result ->
                    status.text = if (code in 200..299) "Appareil déconnecté." else result.optString("error", "Révocation impossible.")
                    loadDevices()
                }
            })
        }
        scroll.addView(list); root.addView(scroll)
        root.addView(button("Retour") { loadLibraries() })
    }
    private fun loadItems(id: String, name: String) {
        request("GET", "/api/items?library=" + URLEncoder.encode(id, "UTF-8")) { code, result ->
            if (code !in 200..299) { status.text = result.optString("error", "Catalogue indisponible."); return@request }
            showItems(id, name, result.optJSONArray("items") ?: JSONArray())
        }
    }
    private fun showItems(libraryId: String, libraryName: String, items: JSONArray) {
        screen(libraryName)
        val scroll = ScrollView(this)
        val list = LinearLayout(this).apply { orientation = LinearLayout.VERTICAL }
        for (i in 0 until items.length()) {
            val item = items.optJSONObject(i) ?: continue
            val file = item.optString("relativePath")
            list.addView(button(item.optString("name", file)) { play(libraryId, file) })
        }
        scroll.addView(list); root.addView(scroll)
        root.addView(button("Retour aux bibliothèques") { loadLibraries() })
    }
    private fun play(library: String, file: String) {
        activeLibrary = library
        activeFile = file
        stopProgressSync()
        val url = "$base/api/stream?library=" + URLEncoder.encode(library, "UTF-8") + "&file=" + URLEncoder.encode(file, "UTF-8")
        val view = PlayerView(this).apply { useController = true; setBackgroundColor(Color.BLACK) }
        screen("Lecture")
        root.addView(view, LinearLayout.LayoutParams(-1, 0, 1f))
        root.addView(button("Retour au catalogue") {
            saveProgress()
            stopProgressSync()
            player?.release(); player = null
            loadItems(library, "Médiathèque")
        })
        player?.release()
        val exo = ExoPlayer.Builder(this)
            .setMediaSourceFactory(DefaultMediaSourceFactory(DefaultHttpDataSource.Factory().setDefaultRequestProperties(mapOf("Authorization" to "Bearer $token"))))
            .build()
        player = exo
        view.player = exo
        val progressUrl = "/api/playback?library=" + URLEncoder.encode(library, "UTF-8") + "&file=" + URLEncoder.encode(file, "UTF-8")
        request("GET", progressUrl) { _, result ->
            if (player !== exo) return@request
            val saved = result.optJSONObject("progress")
            val resumeAt = if (saved != null && !saved.optBoolean("completed")) (saved.optDouble("position", 0.0) * 1000.0).toLong().coerceAtLeast(0L) else 0L
            if (resumeAt > 0L) {
                exo.addListener(object : Player.Listener {
                    override fun onPlaybackStateChanged(state: Int) {
                        if (state == Player.STATE_READY) {
                            exo.seekTo(resumeAt)
                            exo.removeListener(this)
                        }
                    }
                })
            }
            exo.setMediaItem(MediaItem.fromUri(url))
            exo.prepare()
            exo.playWhenReady = true
            startProgressSync()
        }
    }

    private fun startProgressSync() {
        stopProgressSync()
        val task = object : Runnable {
            override fun run() {
                saveProgress()
                mainHandler.postDelayed(this, 10_000L)
            }
        }
        progressTask = task
        mainHandler.postDelayed(task, 10_000L)
    }

    private fun stopProgressSync() {
        progressTask?.let { mainHandler.removeCallbacks(it) }
        progressTask = null
    }

    private fun saveProgress() {
        val exo = player ?: return
        val library = activeLibrary
        val file = activeFile
        val position = exo.currentPosition.coerceAtLeast(0L)
        val duration = exo.duration.takeIf { it > 0L } ?: return
        if (library.isBlank() || file.isBlank()) return
        val payload = JSONObject()
            .put("library", library)
            .put("file", file)
            .put("position", position / 1000.0)
            .put("duration", duration / 1000.0)
            .toString()
        executor.execute {
            try {
                val conn = (URL(base + "/api/playback").openConnection() as HttpURLConnection).apply {
                    requestMethod = "POST"
                    connectTimeout = 5000
                    readTimeout = 8000
                    doOutput = true
                    setRequestProperty("Content-Type", "application/json")
                    setRequestProperty("Authorization", "Bearer $token")
                    outputStream.use { it.write(payload.toByteArray()) }
                }
                conn.responseCode
                conn.disconnect()
            } catch (_: Exception) {
                // A later periodic save will retry without interrupting playback.
            }
        }
    }
    private fun logout() {
        request("POST", "/api/auth/logout", JSONObject()) { _, _ ->
            clearCredentials(); player?.release(); player = null; showConnect()
        }
    }
    override fun onStop() {
        saveProgress()
        stopProgressSync()
        super.onStop()
        player?.pause()
    }
    override fun onDestroy() {
        saveProgress()
        stopProgressSync()
        stopPairCountdown()
        player?.release()
        executor.shutdown()
        super.onDestroy()
    }
}
