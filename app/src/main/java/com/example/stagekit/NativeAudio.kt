package com.example.stagekit

/** Ponte JNI com o motor nativo (Oboe + TinySoundFont). */
object NativeAudio {
    init {
        System.loadLibrary("stagekit")
    }

    external fun start(): Boolean
    external fun stop()

    /** Retorna a quantidade de presets do SF2, ou -1 se falhar. */
    external fun loadSoundFont(path: String): Int
    external fun presetName(index: Int): String
    external fun setPreset(channel: Int, index: Int): Boolean

    external fun noteOn(channel: Int, key: Int, velocity: Int)
    external fun noteOff(channel: Int, key: Int)
    external fun control(channel: Int, cc: Int, value: Int)
    external fun pitchBend(channel: Int, value14: Int)
    external fun allNotesOff()
    external fun setVolume(volume: Float)
    external fun sampleRate(): Int
}
