package com.example.stagekit

import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.mutableIntStateOf
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.setValue

/** Estado observável pela UI (singleton pra simplificar o esqueleto). */
class StageState {
    var sfName by mutableStateOf<String?>(null)
    var presetNames by mutableStateOf(listOf<String>())
    var selectedPreset by mutableIntStateOf(0)
    var loading by mutableStateOf(false)
    var error by mutableStateOf<String?>(null)
    var midiDevices by mutableStateOf(listOf<String>())
    var transpose by mutableIntStateOf(0)
    var octave by mutableIntStateOf(3) // oitava inicial do teclado na tela (C3 = nota 48)
    var volume by mutableFloatStateOf(0.8f)
    var sustain by mutableStateOf(false)
}
