package com.example.stagekit

import android.content.res.Configuration
import android.os.Bundle
import androidx.activity.ComponentActivity
import androidx.activity.compose.rememberLauncherForActivityResult
import androidx.activity.compose.setContent
import androidx.activity.result.contract.ActivityResultContracts
import androidx.compose.foundation.background
import androidx.compose.foundation.clickable
import androidx.compose.foundation.layout.Arrangement
import androidx.compose.foundation.layout.Column
import androidx.compose.foundation.layout.PaddingValues
import androidx.compose.foundation.layout.Row
import androidx.compose.foundation.layout.fillMaxHeight
import androidx.compose.foundation.layout.fillMaxSize
import androidx.compose.foundation.layout.fillMaxWidth
import androidx.compose.foundation.layout.height
import androidx.compose.foundation.layout.padding
import androidx.compose.foundation.layout.safeDrawingPadding
import androidx.compose.foundation.lazy.LazyColumn
import androidx.compose.foundation.lazy.itemsIndexed
import androidx.compose.foundation.rememberScrollState
import androidx.compose.foundation.shape.RoundedCornerShape
import androidx.compose.foundation.verticalScroll
import androidx.compose.material3.Button
import androidx.compose.material3.MaterialTheme
import androidx.compose.material3.OutlinedButton
import androidx.compose.material3.Slider
import androidx.compose.material3.Surface
import androidx.compose.material3.Text
import androidx.compose.material3.darkColorScheme
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableFloatStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Alignment
import androidx.compose.ui.Modifier
import androidx.compose.ui.draw.clip
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.platform.LocalConfiguration
import androidx.compose.ui.platform.LocalContext
import androidx.compose.ui.unit.dp
import androidx.compose.ui.unit.sp
import kotlin.math.abs

class MainActivity : ComponentActivity() {
    private lateinit var midi: MidiInput

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)

        NativeAudio.start()
        NativeAudio.setVolume(StageController.state.volume)
        StageController.loadSaved(this)

        midi = MidiInput(this)
        midi.start()

        setContent {
            MaterialTheme(colorScheme = darkColorScheme()) {
                Surface(Modifier.fillMaxSize()) {
                    StageScreen()
                }
            }
        }
    }

    override fun onDestroy() {
        super.onDestroy()
        if (isFinishing) {
            midi.stop()
            Performer.panic()
            NativeAudio.stop()
        }
    }
}

@Composable
fun StageScreen() {
    val ctx = LocalContext.current
    val s = StageController.state
    val landscape = LocalConfiguration.current.orientation == Configuration.ORIENTATION_LANDSCAPE

    // Retrato: 2 oitavas. Paisagem: 3 oitavas.
    val octaves = if (landscape) 3 else 2
    val octave = s.octave.coerceIn(0, 10 - octaves)

    val picker = rememberLauncherForActivityResult(ActivityResultContracts.OpenDocument()) { uri ->
        if (uri != null) StageController.importSoundFont(ctx, uri)
    }

    Column(
        Modifier
            .fillMaxSize()
            .safeDrawingPadding()
            .padding(12.dp),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        if (landscape) {
            Row(Modifier.weight(1f), horizontalArrangement = Arrangement.spacedBy(12.dp)) {
                ControlsPanel(
                    Modifier.weight(1f).fillMaxHeight(), octave, octaves, scroll = true
                ) { picker.launch(arrayOf("*/*")) }
                PresetList(Modifier.weight(1f).fillMaxHeight())
            }
        } else {
            ControlsPanel(Modifier.fillMaxWidth(), octave, octaves, scroll = false) {
                picker.launch(arrayOf("*/*"))
            }
            PresetList(Modifier.weight(1f).fillMaxWidth())
        }

        PianoKeyboard(
            firstNote = (octave + 1) * 12,
            whiteKeyCount = octaves * 7,
            modifier = Modifier
                .fillMaxWidth()
                .height(if (landscape) 110.dp else 160.dp)
        )
    }
}

@Composable
private fun ControlsPanel(
    modifier: Modifier,
    octave: Int,
    octaves: Int,
    scroll: Boolean,
    onPick: () -> Unit
) {
    val s = StageController.state
    val scrollState = rememberScrollState()
    var bend by remember { mutableFloatStateOf(0.5f) }
    val compact = PaddingValues(horizontal = 12.dp)

    Column(
        modifier.then(if (scroll) Modifier.verticalScroll(scrollState) else Modifier),
        verticalArrangement = Arrangement.spacedBy(10.dp)
    ) {
        // Carregar SF2 + status
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(12.dp)) {
            Button(onClick = onPick, enabled = !s.loading) { Text("Carregar SF2") }
            Column(Modifier.weight(1f)) {
                Text(
                    when {
                        s.loading -> "Carregando…"
                        s.sfName != null -> "${s.sfName} · ${s.presetNames.size} timbres"
                        else -> "Nenhum SoundFont carregado"
                    },
                    fontSize = 14.sp
                )
                Text(
                    if (s.midiDevices.isEmpty()) "MIDI: nenhum teclado conectado"
                    else "MIDI: " + s.midiDevices.joinToString(", "),
                    fontSize = 12.sp,
                    color = Color.Gray
                )
                s.error?.let { Text(it, fontSize = 12.sp, color = MaterialTheme.colorScheme.error) }
            }
        }

        // Transposição + volume
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = { s.transpose = (s.transpose - 1).coerceAtLeast(-12) }, contentPadding = compact) { Text("−") }
            Text("Tom ${if (s.transpose > 0) "+" else ""}${s.transpose}", fontSize = 14.sp)
            OutlinedButton(onClick = { s.transpose = (s.transpose + 1).coerceAtMost(12) }, contentPadding = compact) { Text("+") }
            Text("Vol", fontSize = 12.sp, modifier = Modifier.padding(start = 8.dp))
            Slider(
                value = s.volume,
                onValueChange = { StageController.setVolume(it) },
                modifier = Modifier.weight(1f)
            )
        }

        // Oitava do teclado na tela, sustain e panic
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            OutlinedButton(onClick = { s.octave = (octave - 1).coerceAtLeast(0) }, contentPadding = compact) { Text("Oit −") }
            Text("C$octave–C${octave + octaves}", fontSize = 13.sp)
            OutlinedButton(onClick = { s.octave = (octave + 1).coerceAtMost(10 - octaves) }, contentPadding = compact) { Text("Oit +") }
            if (s.sustain) {
                Button(onClick = { Performer.setSustain(false) }, contentPadding = compact) { Text("Sustain") }
            } else {
                OutlinedButton(onClick = { Performer.setSustain(true) }, contentPadding = compact) { Text("Sustain") }
            }
            OutlinedButton(onClick = { Performer.panic() }, contentPadding = compact) { Text("Panic") }
        }

        // Pitch bend: volta pro centro ao soltar
        Row(verticalAlignment = Alignment.CenterVertically, horizontalArrangement = Arrangement.spacedBy(8.dp)) {
            Text("Pitch", fontSize = 12.sp)
            Slider(
                value = bend,
                onValueChange = {
                    bend = if (abs(it - 0.5f) < 0.03f) 0.5f else it
                    NativeAudio.pitchBend(0, (bend * 16383f).toInt())
                },
                onValueChangeFinished = {
                    bend = 0.5f
                    NativeAudio.pitchBend(0, 8192)
                },
                modifier = Modifier.weight(1f)
            )
        }
    }
}

@Composable
private fun PresetList(modifier: Modifier) {
    val s = StageController.state
    LazyColumn(
        modifier
            .clip(RoundedCornerShape(8.dp))
            .background(Color(0xFF1B1B1F))
    ) {
        itemsIndexed(s.presetNames) { i, name ->
            val sel = i == s.selectedPreset
            Text(
                "${i + 1}. $name",
                modifier = Modifier
                    .fillMaxWidth()
                    .background(if (sel) Color(0xFF2E4A7D) else Color.Transparent)
                    .clickable { StageController.selectPreset(i) }
                    .padding(horizontal = 12.dp, vertical = 10.dp),
                fontSize = 15.sp
            )
        }
    }
}
