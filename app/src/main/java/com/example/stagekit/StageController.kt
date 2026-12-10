package com.example.stagekit

import android.content.Context
import android.net.Uri
import android.provider.OpenableColumns
import java.io.File

/** Carrega SoundFonts e mantém o estado da UI. */
object StageController {
    val state = StageState()

    private const val PREFS = "stagekit"
    private const val KEY_NAME = "sf_name"
    private const val CURRENT = "current.sf2"

    /** Importa um SF2 escolhido pelo usuário (SAF), carrega e guarda como o "atual". */
    fun importSoundFont(ctx: Context, uri: Uri) {
        val app = ctx.applicationContext
        state.loading = true
        state.error = null
        Thread {
            try {
                val name = displayName(app, uri) ?: "soundfont.sf2"
                val tmp = File(app.filesDir, "incoming.sf2")
                app.contentResolver.openInputStream(uri)?.use { input ->
                    tmp.outputStream().use { input.copyTo(it) }
                } ?: throw IllegalStateException("Não consegui ler o arquivo")

                if (loadFile(tmp, name)) {
                    val cur = File(app.filesDir, CURRENT)
                    cur.delete()
                    tmp.renameTo(cur)
                    app.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
                        .edit().putString(KEY_NAME, name).apply()
                } else {
                    tmp.delete()
                }
            } catch (e: Exception) {
                state.error = "Erro ao importar: ${e.message}"
            } finally {
                state.loading = false
            }
        }.start()
    }

    /** Recarrega o último SF2 usado (se existir). */
    fun loadSaved(ctx: Context) {
        val app = ctx.applicationContext
        val f = File(app.filesDir, CURRENT)
        if (!f.exists()) return
        val name = app.getSharedPreferences(PREFS, Context.MODE_PRIVATE)
            .getString(KEY_NAME, f.name) ?: f.name
        state.loading = true
        Thread {
            try {
                loadFile(f, name)
            } finally {
                state.loading = false
            }
        }.start()
    }

    private fun loadFile(file: File, displayName: String): Boolean {
        val n = NativeAudio.loadSoundFont(file.absolutePath)
        if (n <= 0) {
            state.error = "Não consegui abrir esse SoundFont (precisa ser .sf2 válido)"
            return false
        }
        state.presetNames = (0 until n).map { NativeAudio.presetName(it) }
        state.selectedPreset = 0
        state.sfName = displayName
        state.error = null
        return true
    }

    fun selectPreset(index: Int) {
        if (NativeAudio.setPreset(0, index)) state.selectedPreset = index
    }

    fun setVolume(v: Float) {
        state.volume = v
        NativeAudio.setVolume(v)
    }

    private fun displayName(ctx: Context, uri: Uri): String? =
        ctx.contentResolver.query(uri, null, null, null, null)?.use { c ->
            val i = c.getColumnIndex(OpenableColumns.DISPLAY_NAME)
            if (i >= 0 && c.moveToFirst()) c.getString(i) else null
        }
}
