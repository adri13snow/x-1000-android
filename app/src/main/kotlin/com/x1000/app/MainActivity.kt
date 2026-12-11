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
    private var mainHandler: Handler? = null
    private var midiDeviceOpened = false
    private var nativeLibLoaded = false

    override fun onCreate(savedInstanceState: Bundle?) {
        nativeLibLoaded = ensureNativeLibraryLoaded()
        super.onCreate(savedInstanceState)
        mainHandler = Handler(Looper.getMainLooper())
        acquireMulticastLock()
        setupMidi()
    }

    override fun onResume() {
        super.onResume()
        if (multicastLock?.isHeld == false) {
            acquireMulticastLock()
        }
    }

    override fun onPause() {
        releaseMulticastLock()
        super.onPause()
    }

    override fun onDestroy() {
        releaseMidi()
        releaseMulticastLock()
        mainHandler?.removeCallbacksAndMessages(null)
        mainHandler = null
        super.onDestroy()
    }

    private fun ensureNativeLibraryLoaded(): Boolean {
        return try {
            System.loadLibrary("x1000")
            Log.i(TAG, "Libreria nativa libx1000.so cargada")
            true
        } catch (e: UnsatisfiedLinkError) {
            Log.e(TAG, "Error cargando libx1000.so: ${e.message}", e)
            false
        }
    }

    private fun acquireMulticastLock() {
        try {
            val wifi = applicationContext.getSystemService(Context.WIFI_SERVICE) as? WifiManager
            val lock = multicastLock ?: wifi?.createMulticastLock("x1000-link-lock")?.apply {
                setReferenceCounted(false)
            }
            multicastLock = lock
            if (lock != null && !lock.isHeld) {
                lock.acquire()
                Log.i(TAG, "MulticastLock adquirido")
            }
        } catch (e: Exception) {
            Log.w(TAG, "No se pudo adquirir MulticastLock: ${e.message}")
        }
    }

    private fun releaseMulticastLock() {
        try {
            multicastLock?.let { lock ->
                if (lock.isHeld) {
                    lock.release()
                    Log.i(TAG, "MulticastLock liberado")
                }
            }
        } catch (e: Exception) {
            Log.w(TAG, "Error al liberar MulticastLock: ${e.message}")
        }
    }

    private fun setupMidi() {
        val manager = getSystemService(Context.MIDI_SERVICE) as? MidiManager ?: return
        val handler = mainHandler ?: Handler(Looper.getMainLooper()).also { mainHandler = it }
        midiManager = manager

        val callback = object : MidiManager.DeviceCallback() {
            override fun onDeviceAdded(device: MidiDeviceInfo?) {
                device?.let { openMidiDevice(manager, it, handler) }
            }

            override fun onDeviceRemoved(device: MidiDeviceInfo?) {
                notifyMidiClosedIfNeeded()
            }
        }

        deviceCallback = callback
        manager.registerDeviceCallback(callback, handler)

        for (info in manager.devices) {
            openMidiDevice(manager, info, handler)
        }
    }

    private fun openMidiDevice(manager: MidiManager, info: MidiDeviceInfo, handler: Handler) {
        manager.openDevice(info, { device ->
            if (device != null) {
                midiDeviceOpened = true
                if (nativeLibLoaded) {
                    nativeOnMidiDeviceOpened(device)
                }
            }
        }, handler)
    }

    private fun notifyMidiClosedIfNeeded() {
        if (midiDeviceOpened) {
            midiDeviceOpened = false
            if (nativeLibLoaded) {
                nativeOnMidiDeviceClosed()
            }
        }
    }

    private fun releaseMidi() {
        val manager = midiManager
        val callback = deviceCallback
        if (manager != null && callback != null) {
            try {
                manager.unregisterDeviceCallback(callback)
            } catch (e: Exception) {
                Log.w(TAG, "Error al desregistrar callback MIDI: ${e.message}")
            }
        }
        deviceCallback = null
        notifyMidiClosedIfNeeded()
    }

    private external fun nativeOnMidiDeviceOpened(device: Any)
    private external fun nativeOnMidiDeviceClosed()

    companion object {
        private const val TAG = "x1000"
    }
}
