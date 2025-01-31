package com.example.osc

import android.util.Log
import com.illposed.osc.OSCMessage
import com.illposed.osc.OSCMessageEvent
import com.illposed.osc.OSCMessageListener
import com.illposed.osc.transport.udp.OSCPortIn
import com.illposed.osc.transport.udp.OSCPortOut
import java.net.InetAddress
import java.net.InetSocketAddress

class OSCClient(address: String?, port: Int) {
    private var oscPortOut: OSCPortOut? = null
    private var oscPortIn: OSCPortIn? = null  // For receiving OSC messages

    init {
        try {
            val inetAddress = InetAddress.getByName(address)
            oscPortOut = OSCPortOut(inetAddress, port)
            Log.d("OSCClient", "OSC Client initialized: $inetAddress:$port")
        } catch (e: Exception) {
            e.printStackTrace()
            Log.e("OSCClient", "Error initializing OSC Client", e)
        }
    }

    // Method to send an OSC message
    fun sendMessage(path: String?, vararg args: Any?) {
        val arguments: MutableList<Any?> = ArrayList()
        for (arg in args) {
            arguments.add(arg)
        }
        val message = OSCMessage(path, arguments)

        try {
            Log.d("OSCClient", "Sending message: $path with arguments $arguments")
            oscPortOut?.send(message)
            Log.d("OSCClient", "Message sent")
        } catch (e: Exception) {
            e.printStackTrace()
            Log.e("OSCClient", "Error sending message", e)
        }
    }

    // Method to start listening for OSC messages
    fun startListening(port: Int, messageAddress: String) {
        try {
            oscPortIn = OSCPortIn(InetSocketAddress(port))  // Listen on the specified port

            // Create a listener for incoming OSC messages
            val messageListener = object : OSCMessageListener {
                override fun acceptMessage(event: OSCMessageEvent?) {
                    event?.message?.let { oscMessage ->
                        // Manually filter messages by address
                        if (oscMessage.address == messageAddress) {
                            Log.d("OSCClient", "Received OSC message: ${oscMessage.address} with arguments ${oscMessage.arguments}")
                            // Handle the OSC message as needed
                        }
                    }
                }
            }

            // Register the listener without using a MessageSelector
            oscPortIn?.dispatcher?.addListener(null, messageListener)  // 'null' for MessageSelector

            oscPortIn?.startListening()  // Start listening for messages
            Log.d("OSCClient", "OSC Client started listening on port $port")
        } catch (e: Exception) {
            e.printStackTrace()
            Log.e("OSCClient", "Error starting OSC listener", e)
        }
    }

    // Method to stop listening for OSC messages
    fun stopListening() {
        oscPortIn?.stopListening()
        Log.d("OSCClient", "OSC Client stopped listening")
    }

    fun close() {
        try {
            oscPortOut?.close()
            oscPortIn?.close()  // Close the receiving port as well
            Log.d("OSCClient", "OSC Client connection closed")
        } catch (e: Exception) {
            Log.e("OSCClient", "Error closing OSC Client", e)
        }
    }
}
