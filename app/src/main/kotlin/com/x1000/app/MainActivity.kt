package com.x1000.app

import android.content.Context
import android.media.midi.MidiDeviceInfo
import android.media.midi.MidiManager
import android.net.wifi.WifiManager
import android.os.Bundle
import android.os.Handler
import android.os.Looper
import android.util.Log
import com.google.androidgamesdk.GameActivity

class MainActivity : GameActivity() {

    private var multicastLock: WifiManager.MulticastLock? = null
    private var midiManager: MidiManager? = null
    private var deviceCallback: MidiManager.DeviceCallback? = null

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        acquireMulticastLock()
        setupMidi()
    }

    override fun onDestroy() {
        releaseMidi()
        releaseMulticastLock()
        super.onDestroy()
    }

    private fun acquireMulticastLock() {
        try {
            val wifi = applicationContext.getSystemService(Context.WIFI_SERVICE) as? WifiManager
            multicastLock = wifi?.createMulticastLock("x1000-link-lock")?.apply {
                setReferenceCounted(false)
                if (!isHeld) acquire()
            }
        } catch (e: Exception) {
            Log.w("x1000", "No se pudo adquirir MulticastLock: ${e.message}")
        }
    }

    private fun releaseMulticastLock() {
        try {
            multicastLock?.let {
                if (it.isHeld) it.release()
            }
            multicastLock = null
        } catch (_: Exception) {
        }
    }

    private fun setupMidi() {
        midiManager = getSystemService(Context.MIDI_SERVICE) as? MidiManager
        val manager = midiManager ?: return

        val callback = object : MidiManager.DeviceCallback() {
            override fun onDeviceAdded(device: MidiDeviceInfo?) {
                device?.let { openMidiDevice(manager, it) }
            }

            override fun onDeviceRemoved(device: MidiDeviceInfo?) {
                nativeOnMidiDeviceClosed()
            }
        }
        deviceCallback = callback
        manager.registerDeviceCallback(callback, Handler(Looper.getMainLooper()))

        for (info in manager.devices) {
            openMidiDevice(manager, info)
        }
    }

    private fun openMidiDevice(manager: MidiManager, info: MidiDeviceInfo) {
        manager.openDevice(info, { device ->
            if (device != null) {
                nativeOnMidiDeviceOpened(device)
            }
        }, Handler(Looper.getMainLooper()))
    }

    private fun releaseMidi() {
        val manager = midiManager
        val cb = deviceCallback
        if (manager != null && cb != null) {
            manager.unregisterDeviceCallback(cb)
        }
        deviceCallback = null
        nativeOnMidiDeviceClosed()
    }

    private external fun nativeOnMidiDeviceOpened(device: Any)
    private external fun nativeOnMidiDeviceClosed()

    companion object {
        init {
            System.loadLibrary("x1000")
        }
    }
}
