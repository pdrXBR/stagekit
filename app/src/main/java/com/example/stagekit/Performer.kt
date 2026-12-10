package com.example.stagekit

/**
 * Camada entre as fontes de entrada (MIDI USB, teclado na tela) e o motor.
 * Aqui entram transposição e, no futuro, a cadeia de processadores MIDI
 * (acordes de um dedo, splits, layers...).
 *
 * Por enquanto todo MIDI recebido toca no canal 0 do motor (modo "omni").
 */
object Performer {
    private const val CH = 0
    private val sounding = IntArray(128) { -1 } // nota original -> nota tocada (já transposta)

    @Synchronized
    fun noteOn(key: Int, velocity: Int) {
        if (key !in 0..127) return
        val played = (key + StageController.state.transpose).coerceIn(0, 127)
        if (sounding[key] >= 0) NativeAudio.noteOff(CH, sounding[key])
        sounding[key] = played
        NativeAudio.noteOn(CH, played, velocity.coerceIn(1, 127))
    }

    @Synchronized
    fun noteOff(key: Int) {
        if (key !in 0..127) return
        val played = sounding[key]
        if (played >= 0) {
            NativeAudio.noteOff(CH, played)
            sounding[key] = -1
        }
    }

    fun setSustain(on: Boolean) {
        StageController.state.sustain = on
        NativeAudio.control(CH, 64, if (on) 127 else 0)
    }

    /** Corta tudo na hora: notas, sustain e qualquer nota presa. */
    @Synchronized
    fun panic() {
        sounding.fill(-1)
        StageController.state.sustain = false
        NativeAudio.control(CH, 64, 0)
        NativeAudio.control(CH, 120, 0) // all sound off
        NativeAudio.allNotesOff()
    }

    /** Mensagem MIDI já separada: status (com canal), data1, data2. */
    fun onMidi(status: Int, d1: Int, d2: Int) {
        when (status and 0xF0) {
            0x90 -> if (d2 == 0) noteOff(d1) else noteOn(d1, d2)
            0x80 -> noteOff(d1)
            0xB0 -> {
                if (d1 == 64) StageController.state.sustain = d2 >= 64 // mantém o botão em sincronia
                NativeAudio.control(CH, d1, d2) // sustain (CC64), volume, expressão...
            }
            0xE0 -> NativeAudio.pitchBend(CH, d1 or (d2 shl 7))
            0xC0 -> StageController.selectPreset(d1) // program change troca o timbre
        }
    }
}
