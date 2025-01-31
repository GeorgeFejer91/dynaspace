package com.example.osc

import android.content.Context
import android.content.pm.PackageManager
import android.hardware.Sensor
import android.hardware.SensorEvent
import android.hardware.SensorEventListener
import android.hardware.SensorManager
import android.os.Build
import android.os.Bundle
import android.os.VibrationEffect
import android.os.Vibrator
import android.widget.Button
import android.widget.TextView
import androidx.appcompat.app.AppCompatActivity
import androidx.lifecycle.lifecycleScope
import kotlinx.coroutines.withContext
import kotlinx.coroutines.Dispatchers
import kotlinx.coroutines.launch
import kotlin.random.Random
import android.util.Log
import java.net.DatagramPacket
import java.net.DatagramSocket


class MainActivity : AppCompatActivity(), SensorEventListener {

    private var isRunning = false  // Tracks whether the audio is playing
    private var canAutoRestart = false  // Controls if auto-restart is allowed after stopping
    private var lastStopTime: Long = 0  // Stores the time when audio was stopped
    private lateinit var sensorManager: SensorManager
    private var accelerometer: Sensor? = null
    private lateinit var refreshRateTextView: TextView
    private lateinit var lowLatencyTextView: TextView
    private lateinit var proFeatureTextView: TextView
    private var lastTimestamp: Long = 0
    private var hasCheckedFrequency = false
    private var randomDelay: Int = 0
    private var isAudioPlaying: Boolean = false

    // Variables for frequency calculation
    private var sampleCount = 0
    private var totalInterval: Long = 0
    private val sampleThreshold = 100  // Number of samples to calculate frequency
    private var frequencyExceeded = false  // Indicator to stop measuring after 400 Hz
    private lateinit var oscClient: OSCClient
    private var lastDetectionTime: Long = 0
    private val detectionCooldown: Long = 1000  // Cooldown of 1 second in milliseconds

    // Native methods
    external fun initializeOnsetDetector()
    external fun updateAccelerometerData(x: Float, y: Float, z: Float)
    external fun createEngine()
    external fun createUriAudioPlayer(byteArray: ByteArray, sampleRate: Int, channelCount: Int, randomDelay: Int)
    external fun stopAudioPlayer()

    companion object {
        init {
            System.loadLibrary("native-lib")
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {
        super.onCreate(savedInstanceState)
        setContentView(R.layout.activity_main)

        initializeOnsetDetector()

        refreshRateTextView = findViewById(R.id.refresh_rate_text_view)
        lowLatencyTextView = findViewById(R.id.low_latency_text_view)
        proFeatureTextView = findViewById(R.id.pro_feature_text_view)
        val sendButton: Button = findViewById(R.id.sendButton)

        createEngine()  // Initialize JNI engine

        val hasLowLatencyFeature = packageManager.hasSystemFeature(PackageManager.FEATURE_AUDIO_LOW_LATENCY)
        val hasProFeature = packageManager.hasSystemFeature(PackageManager.FEATURE_AUDIO_PRO)
        lowLatencyTextView.text = "Low Latency Feature: $hasLowLatencyFeature"
        proFeatureTextView.text = "Pro Audio Feature: $hasProFeature"

        sensorManager = getSystemService(SENSOR_SERVICE) as SensorManager
        accelerometer = sensorManager.getDefaultSensor(Sensor.TYPE_ACCELEROMETER)
        accelerometer?.also { sensor ->
            sensorManager.registerListener(this, sensor, SensorManager.SENSOR_DELAY_FASTEST)
        }

        // Send OSC only when the button is pressed manually
        sendButton.setOnClickListener {
            if (!isAudioPlaying) {
                playSound()
            }

            if (isRunning) {
                stopAudioPlayer()
                isRunning = false
                canAutoRestart = false  // Disable auto-restart after manual stop
                sendButton.text = "Start"
            } else {
                playSound()
                isRunning = true
                sendButton.text = "Stop"
            }
        }
    }

    fun updateValues(magnitude: Float, detectionValue: Float) {
        if (magnitude.isFinite() && detectionValue.isFinite()) {
            findViewById<TextView>(R.id.magnitude_text).text = "Magnitude: $magnitude"
            findViewById<TextView>(R.id.detection_value_text).text = "Detection Value: $detectionValue"
        } else {
            Log.e("MainActivity", "Invalid magnitude or detection value: Magnitude=$magnitude, DetectionValue=$detectionValue")
        }
    }

    // This method will be triggered by accelerometer onset detection to stop the audio
    fun handleDetection() {
        val currentTime = System.currentTimeMillis()

        // Check if the cooldown period has passed
        if (currentTime - lastDetectionTime > detectionCooldown) {
            // Stop the audio only if it's currently running
            if (isRunning) {
                stopAudioPlayer()
                isRunning = false
                lastStopTime = currentTime
                canAutoRestart = true  // Enable auto-restart after receiving the UDP message
                // Update the button label on the main thread
                lifecycleScope.launch(Dispatchers.Main) {
                    findViewById<Button>(R.id.sendButton).text = "Start"  // Update the button label to "Start"
                }

                // Replace the coroutine with UDP listening for a message to restart the audio
                lifecycleScope.launch(Dispatchers.IO) {
                    waitForUdpMessage()  // Wait for a UDP message

                    if (!isRunning && canAutoRestart) {  // Ensure audio isn't manually started
                        playSound()

                        // Switch back to the main thread to update UI elements
                        withContext(Dispatchers.Main) {
                            isRunning = true
                            canAutoRestart = false  // Prevent further automatic starts
                            findViewById<Button>(R.id.sendButton).text = "Stop"  // Update the button label to "Stop"
                        }
                    }
                }
            }

            lastDetectionTime = currentTime  // Update the last detection time
        }
    }


    private fun playSound() {
        randomDelay = Random.nextInt(500, 2501)  // Generate a new random delay each time the audio starts
        oscClient = OSCClient("192.168.1.111", 7200)  // Replace with your OSC server's IP address and port

        lifecycleScope.launch(Dispatchers.IO) {
            // Send OSC message with the new random delay
            oscClient.sendMessage("/randDelay", randomDelay)
        }

        val resId = R.raw.soundirak
        val inputStream = resources.openRawResource(resId)
        val byteArray = inputStream.readBytes()
        inputStream.close()

        val sampleRate = 48000  // Ensure this matches your sample rate
        val channels = 2  // Mono or Stereo

        // Start the audio player
        createUriAudioPlayer(byteArray, sampleRate, channels, randomDelay)
    }

    // Listen for UDP messages to trigger the restart
    suspend fun waitForUdpMessage() {
        val port = 8080  // Define the port to listen on
        val buffer = ByteArray(1024)
        val socket = DatagramSocket(port)

        try {
            val packet = DatagramPacket(buffer, buffer.size)
            Log.d("UDP", "Waiting for UDP message...")

            // Wait for a packet to be received
            socket.receive(packet)
            val receivedMessage = String(packet.data, 0, packet.length)
            Log.d("UDP", "Received UDP message: $receivedMessage")
        } catch (e: Exception) {
            Log.e("UDP", "Error receiving UDP message", e)
        } finally {
            socket.close()  // Close the socket after the message is received
        }
    }

    override fun onSensorChanged(event: SensorEvent?) {
        event?.let {
            val currentTimestamp = it.timestamp
            val x = it.values[0]
            val y = it.values[1]
            val z = it.values[2]

            // Always update accelerometer data for magnitude and detection
            updateAccelerometerData(x, y, z)

            if (frequencyExceeded) {
                // Skip refresh rate processing but continue updating accelerometer data
                return
            }

            if (lastTimestamp != 0L) {
                val deltaTime = (currentTimestamp - lastTimestamp) / 1_000_000  // Convert to milliseconds
                totalInterval += deltaTime
                sampleCount++

                if (sampleCount >= sampleThreshold) {
                    val averageInterval = totalInterval / sampleCount.toFloat()
                    val refreshRate = 1000.0f / averageInterval  // Hz

                    if (refreshRate > 400.0f) {
                        refreshRateTextView.text = "Refresh Rate exceeded 400 Hz, stopping measurement"
                        frequencyExceeded = true
                    } else {
                        refreshRateTextView.text = "Refresh Rate: %.2f Hz".format(refreshRate)
                    }

                    // Reset counters
                    sampleCount = 0
                    totalInterval = 0
                }
            }

            lastTimestamp = currentTimestamp
        }
    }

    override fun onAccuracyChanged(sensor: Sensor?, accuracy: Int) {}

    override fun onPause() {
        super.onPause()
        sensorManager.unregisterListener(this)
    }

    override fun onResume() {
        super.onResume()
        if (!frequencyExceeded && !hasCheckedFrequency) {
            accelerometer?.also { sensor ->
                sensorManager.registerListener(this, sensor, SensorManager.SENSOR_DELAY_FASTEST)
            }
        }
    }

    fun vibratePhone(duration: Long) {
        val vibrator = getSystemService(Context.VIBRATOR_SERVICE) as Vibrator
        if (vibrator.hasVibrator()) {
            if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.O) {
                val vibrationEffect = VibrationEffect.createOneShot(duration, 255)  // Maximum amplitude
                vibrator.vibrate(vibrationEffect)
            } else {
                vibrator.vibrate(duration)
            }
        }
    }


    fun sendTimeDifference(timeDiff: Int) {
        Log.d("MainActivity", "Vibration-Onset Time Difference: $timeDiff ms")
        oscClient = OSCClient("192.168.1.111", 8000)  // Replace with your OSC server's IP address and port

        // Send OSC message with the time difference between vibration and onset detection
        lifecycleScope.launch(Dispatchers.IO) {
            oscClient.sendMessage("/vibration_onset_time_diff", timeDiff)
        }
    }
}
