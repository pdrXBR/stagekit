package com.example.stagekit

import android.content.Context
import android.media.midi.MidiDevice
import android.media.midi.MidiDeviceInfo
import android.media.midi.MidiManager
import android.media.midi.MidiOutputPort
import android.media.midi.MidiReceiver
import android.os.Handler
import android.os.Looper

/**
 * Escuta todos os dispositivos MIDI que "enviam" dados pro app (teclado USB/Bluetooth)
 * e repassa as mensagens pro [Performer]. Conecta/desconecta sozinho ao plugar/desplugar.
 */
class MidiInput(context: Context) {
    private val manager = context.getSystemService(Context.MIDI_SERVICE) as MidiManager
    private val handler = Handler(Looper.getMainLooper())

    private class Open(val device: MidiDevice, val port: MidiOutputPort, val name: String)

    private val open = mutableMapOf<Int, Open>()

    private val receiver = object : MidiReceiver() {
        override fun onSend(msg: ByteArray, offset: Int, count: Int, timestamp: Long) {
            parse(msg, offset, count)
        }
    }

    private val callback = object : MidiManager.DeviceCallback() {
        override fun onDeviceAdded(info: MidiDeviceInfo) = connect(info)
        override fun onDeviceRemoved(info: MidiDeviceInfo) = disconnect(info.id)
    }

    fun start() {
        manager.registerDeviceCallback(callback, handler)
        manager.devices.forEach { connect(it) }
    }

    fun stop() {
        manager.unregisterDeviceCallback(callback)
        synchronized(open) {
            open.values.forEach { closeQuietly(it) }
            open.clear()
        }
        publish()
    }

    private fun connect(info: MidiDeviceInfo) {
        if (info.outputPortCount == 0) return // nada pra receber desse dispositivo
        manager.openDevice(info, { device ->
            if (device == null) return@openDevice
            val port = device.openOutputPort(0)
            if (port == null) {
                device.close()
                return@openDevice
            }
            port.connect(receiver)
            val name = info.properties.getString(MidiDeviceInfo.PROPERTY_NAME) ?: "MIDI ${info.id}"
            synchronized(open) { open[info.id] = Open(device, port, name) }
            publish()
        }, handler)
    }

    private fun disconnect(id: Int) {
        synchronized(open) { open.remove(id)?.let { closeQuietly(it) } }
        publish()
    }

    private fun closeQuietly(o: Open) {
        try { o.port.disconnect(receiver); o.port.close() } catch (_: Exception) {}
        try { o.device.close() } catch (_: Exception) {}
    }

    private fun publish() {
        val names = synchronized(open) { open.values.map { it.name } }
        StageController.state.midiDevices = names
    }

    /** Pode chegar mais de uma mensagem MIDI por buffer. */
    private fun parse(msg: ByteArray, offset: Int, count: Int) {
        var i = offset
        val end = offset + count
        while (i < end) {
            val status = msg[i].toInt() and 0xFF
            if (status < 0x80) { i++; continue } // dado solto, ignora
            when {
                status == 0xF0 -> { // SysEx: pula até o F7
                    i++
                    while (i < end && (msg[i].toInt() and 0xFF) != 0xF7) i++
                    i++
                }
                status >= 0xF8 -> i++                 // realtime (clock etc.)
                status == 0xF1 || status == 0xF3 -> i += 2
                status == 0xF2 -> i += 3
                status >= 0xF0 -> i++
                else -> {
                    val type = status and 0xF0
                    if (type == 0xC0 || type == 0xD0) { // 2 bytes
                        if (i + 1 >= end) return
                        Performer.onMidi(status, msg[i + 1].toInt() and 0x7F, 0)
                        i += 2
                    } else {                            // 3 bytes
                        if (i + 2 >= end) return
                        Performer.onMidi(
                            status,
                            msg[i + 1].toInt() and 0x7F,
                            msg[i + 2].toInt() and 0x7F
                        )
                        i += 3
                    }
                }
            }
        }
    }
}
