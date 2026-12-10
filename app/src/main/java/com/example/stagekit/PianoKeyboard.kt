package com.example.stagekit

import androidx.compose.foundation.Canvas
import androidx.compose.runtime.Composable
import androidx.compose.runtime.getValue
import androidx.compose.runtime.mutableStateOf
import androidx.compose.runtime.remember
import androidx.compose.runtime.setValue
import androidx.compose.ui.Modifier
import androidx.compose.ui.geometry.Offset
import androidx.compose.ui.geometry.Size
import androidx.compose.ui.graphics.Color
import androidx.compose.ui.graphics.drawscope.Stroke
import androidx.compose.ui.input.pointer.pointerInput
import androidx.compose.ui.text.TextStyle
import androidx.compose.ui.text.drawText
import androidx.compose.ui.text.rememberTextMeasurer
import androidx.compose.ui.unit.sp

private val WHITE_PCS = intArrayOf(0, 2, 4, 5, 7, 9, 11)          // C D E F G A B
private val BLACK_AFTER = booleanArrayOf(true, true, false, true, true, true, false)

private class Hit(val note: Int, val velocity: Int)

/** Geometria do teclado: teclas brancas iguais, pretas por cima das divisões. */
private class KeyLayout(val firstNote: Int, val whiteCount: Int, val w: Float, val h: Float) {
    val whiteW = w / whiteCount
    val blackW = whiteW * 0.62f
    val blackH = h * 0.60f

    fun whiteNote(i: Int) = firstNote + (i / 7) * 12 + WHITE_PCS[i % 7]
    fun hasBlackAfter(i: Int) = i + 1 < whiteCount && BLACK_AFTER[i % 7]
    fun blackX(i: Int) = (i + 1) * whiteW - blackW / 2f

    fun hit(x: Float, y: Float): Hit? {
        if (x < 0f || x >= w || y < 0f || y > h) return null
        val wi = (x / whiteW).toInt().coerceIn(0, whiteCount - 1)
        if (y <= blackH) {
            for (i in intArrayOf(wi - 1, wi)) { // preta à esquerda ou à direita da branca tocada
                if (i >= 0 && hasBlackAfter(i)) {
                    val bx = blackX(i)
                    if (x >= bx && x <= bx + blackW) return Hit(whiteNote(i) + 1, velocity(y, blackH))
                }
            }
        }
        return Hit(whiteNote(wi), velocity(y, h))
    }

    // Quanto mais perto do fundo da tecla, mais forte (como num piano de verdade).
    private fun velocity(y: Float, keyH: Float): Int =
        (35 + 92 * (y / keyH).coerceIn(0f, 1f)).toInt().coerceIn(1, 127)
}

/**
 * Teclado de piano na tela: multitouch, glissando (deslizar o dedo troca de nota)
 * e velocity pela altura do toque. [firstNote] deve ser um Dó (múltiplo de 12).
 */
@Composable
fun PianoKeyboard(firstNote: Int, whiteKeyCount: Int, modifier: Modifier = Modifier) {
    var pressed by remember { mutableStateOf(setOf<Int>()) }
    val measurer = rememberTextMeasurer()

    Canvas(
        modifier.pointerInput(firstNote, whiteKeyCount) {
            val active = HashMap<Long, Int>() // id do dedo -> nota que ele está segurando
            try {
                awaitPointerEventScope {
                    while (true) {
                        val event = awaitPointerEvent()
                        val layout = KeyLayout(
                            firstNote, whiteKeyCount,
                            size.width.toFloat(), size.height.toFloat()
                        )
                        for (ch in event.changes) {
                            val id = ch.id.value
                            if (ch.pressed) {
                                val hit = layout.hit(ch.position.x, ch.position.y)
                                val cur = active[id]
                                if (hit == null) {
                                    if (cur != null) { Performer.noteOff(cur); active.remove(id) }
                                } else if (cur != hit.note) {
                                    if (cur != null) Performer.noteOff(cur)
                                    Performer.noteOn(hit.note, hit.velocity)
                                    active[id] = hit.note
                                }
                                ch.consume()
                            } else {
                                active.remove(id)?.let { Performer.noteOff(it) }
                            }
                        }
                        pressed = active.values.toSet()
                    }
                }
            } finally {
                // Se o teclado sair da tela ou mudar de faixa, não deixa nota presa.
                active.values.forEach { Performer.noteOff(it) }
                active.clear()
                pressed = emptySet()
            }
        }
    ) {
        val l = KeyLayout(firstNote, whiteKeyCount, size.width, size.height)

        for (i in 0 until whiteKeyCount) {
            val note = l.whiteNote(i)
            val topLeft = Offset(i * l.whiteW, 0f)
            val keySize = Size(l.whiteW, l.h)
            drawRect(
                if (note in pressed) Color(0xFF8FB8FF) else Color(0xFFF4F4F6),
                topLeft, keySize
            )
            drawRect(Color(0xFF9A9AA2), topLeft, keySize, style = Stroke(width = 1.5f))
            if (note % 12 == 0) {
                drawText(
                    measurer, "C${note / 12 - 1}",
                    topLeft = Offset(topLeft.x + 6f, l.h - 34f),
                    style = TextStyle(color = Color(0xFF55555C), fontSize = 11.sp)
                )
            }
        }
        for (i in 0 until whiteKeyCount) {
            if (!l.hasBlackAfter(i)) continue
            val note = l.whiteNote(i) + 1
            drawRect(
                if (note in pressed) Color(0xFF3A6FD8) else Color(0xFF1C1C20),
                Offset(l.blackX(i), 0f), Size(l.blackW, l.blackH)
            )
        }
    }
}
