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
import kotlinx.coroutines.delay
import kotlinx.coroutines.launch
import kotlin.random.Random
import android.util.Log
import java.net.DatagramPacket
import java.net.DatagramSocket
import android.graphics.Color
import android.view.View
import android.view.MotionEvent
import android.app.AlertDialog
import android.widget.EditText
import java.io.File
import java.io.FileWriter
import java.io.IOException
import android.os.Environment
import android.animation.ArgbEvaluator
import android.animation.ValueAnimator
import android.view.animation.AccelerateDecelerateInterpolator
import android.view.ViewGroup

import android.view.LayoutInflater
import android.widget.ImageButton
import androidx.constraintlayout.widget.ConstraintLayout
import android.widget.Toast



class MainActivity : AppCompatActivity(), SensorEventListener {
    private var isFirstClick = true
    private var fin = false
    private var possible = true
    private var noVib = false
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
    private val detectionCooldown: Long = 50  // Cooldown of 1 second in milliseconds
    private var runCount = 0 // Compteur global pour limiter les exécutions
    private val maxRuns = 77  // Limite de 77 exécutions
    private lateinit var valuesInRange: IntArray
    private lateinit var booleanVector: BooleanArray
    private lateinit var equalDistributionValues: IntArray
    private lateinit var timeArray: IntArray
    private val csvDataList = mutableListOf<Quadruple<Int, Boolean, Int, Int>>()

    // Native methods
    external fun initializeOnsetDetector()
    external fun updateAccelerometerData(x: Float, y: Float, z: Float)
    external fun createEngine()
    external fun createUriAudioPlayer(byteArray: ByteArray, sampleRate: Int, channelCount: Int, randomDelay: Int)
    external fun stopAudioPlayer()
    external fun startFadeOut(duration: Int)
    external fun setLastTouchTime(touchTime: Long)

    external fun initRandGenerator(): Long
    external fun getValuesInRange(ptr: Long): IntArray
    external fun getBooleanVector(ptr: Long): BooleanArray
    external fun getEqualDistributionValues(ptr: Long): IntArray
    external fun isAudioPlayerRunning(): Boolean

    private var randGeneratorPtr: Long = 0  // Pointer to RandGenerator

    data class Quadruple<A, B, C, D>(
        val first: A,
        val second: B,
        val third: C,
        val fourth: D
    )

    companion object {
        init {
            System.loadLibrary("native-lib")
        }
    }

    override fun onCreate(savedInstanceState: Bundle?) {

        super.onCreate(savedInstanceState)



        setContentView(R.layout.activity_main)





        // Initialize RandGenerator and store the pointer
        randGeneratorPtr = initRandGenerator()

        // Retrieve and log the values from RandGenerator
        valuesInRange = getValuesInRange(randGeneratorPtr)
        booleanVector = getBooleanVector(randGeneratorPtr)
        equalDistributionValues = getEqualDistributionValues(randGeneratorPtr)
        timeArray =  intArrayOf(105, 1625, 2385, 2765, 2955, 3050,0)
        //timeArray =  intArrayOf(105, 105, 105, 105, 105, 105,0)

        Log.d("MainActivity", "Values in Range: ${valuesInRange.contentToString()}")
        Log.d("MainActivity", "Boolean Vector: ${booleanVector.contentToString()}")
        Log.d("MainActivity", "Equal Distribution Values: ${equalDistributionValues.contentToString()}")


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


        val rootView: ConstraintLayout = findViewById(R.id.rootLayout)

        val popupView = LayoutInflater.from(this).inflate(R.layout.popup_layout, rootView, false)

        popupView.layoutParams = ViewGroup.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT,
            ViewGroup.LayoutParams.MATCH_PARENT
        )

        rootView.addView(popupView)
        popupView.bringToFront() // This ensures it overlays other views

        val closeButton: Button = popupView.findViewById(R.id.closeButton)
        closeButton.setOnClickListener {
            rootView.removeView(popupView) // Remove the pop-up
        }


        // Send OSC only when the button is pressed manually
        // Configuration du bouton pour le démarrage manuel
        sendButton.setOnClickListener {
            if (isFirstClick) {
                sendButton.setBackgroundResource(R.drawable.button_ripple_clicked)
                sendButton.setTextColor(Color.WHITE)
                isFirstClick = false
            }
            if (isRunning) {
                // Stop the experiment
               // startFadeOut(150)  // Start a fade-out with a duration of 150 ms
                isRunning = false
                canAutoRestart = false

                // Save the CSV data
                showFilenameDialog()

                // Update button text to reflect stopped state
                sendButton.text = "Finished"
            } else {
                // Restart the experiment if not finished
                if (runCount < maxRuns - 1) {
                    playSound()
                    isRunning = true
                    sendButton.text = "Abort"
                    moveButton(sendButton)

                } else {
                    sendButton.isEnabled = false
                    sendButton.text = "Finished"
                }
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
    private fun animateColorTransition(view: View, startColor: Int, endColor: Int) {
        val colorAnimator = ValueAnimator.ofObject(ArgbEvaluator(), startColor, endColor).apply {
            duration = 400  // Duration of the transition in milliseconds
            interpolator = AccelerateDecelerateInterpolator()  // Set the non-linear interpolator
            addUpdateListener { animator ->
                view.setBackgroundColor(animator.animatedValue as Int)
            }
        }
        colorAnimator.start()
    }

    // This method will be triggered by accelerometer onset detection to stop the audio
    fun handleDetection() {
        val currentTime = System.currentTimeMillis()
        val rootLayout = findViewById<View>(R.id.rootLayout)  // Get root layout

        if (currentTime - lastDetectionTime > detectionCooldown && runCount < maxRuns-1) {
            if (isRunning) {
               // startFadeOut(150)  // Start a fade-out with a duration of 150 ms

                // stopAudioPlayer()
                isRunning = false
                lastStopTime = currentTime
                canAutoRestart = true

                // Start the color transition from yellow to gray
                if (!noVib && possible){
                    animateColorTransition(rootLayout, Color.parseColor("#f8ffcc"), Color.parseColor("#828282"))
                    findViewById<Button>(R.id.sendButton).text = "Abort"}

                lifecycleScope.launch(Dispatchers.IO) {
                    waitForRestart()

                    if (!isRunning && canAutoRestart) {
                        playSound()
                        withContext(Dispatchers.Main) {
                            isRunning = true
                            canAutoRestart = false
                            findViewById<Button>(R.id.sendButton).text = "Abort"
                        }
                    }
                }
            }
            lastDetectionTime = currentTime
        } else if (runCount >= maxRuns-1) {
            if(runCount < maxRuns ) {
                if (!noVib && possible){
                    animateColorTransition(rootLayout, Color.parseColor("#f8ffcc"), Color.parseColor("#828282"))}
                lifecycleScope.launch(Dispatchers.Main) {
                    delay(200)  // Delay for 200 milliseconds
                }
            }
            lifecycleScope.launch(Dispatchers.Main) {
                findViewById<Button>(R.id.sendButton).isEnabled = false
                findViewById<Button>(R.id.sendButton).text = "Finished"
            }
        }
    }


    private fun playSound() {


        randomDelay = timeArray[equalDistributionValues[runCount]]  // Generate a random delay between T0-T6
        //randomDelay = 0
        noVib = false
        lifecycleScope.launch(Dispatchers.IO) {
            // Initialize audio player in the background
            val resId = if (booleanVector[runCount]) {
                //R.raw.soundb
                R.raw.bursttrainlooming
            } else {
                //R.raw.soundb
                R.raw.bursttrainfixe
            }
            val inputStream = resources.openRawResource(resId)
            val byteArray = inputStream.readBytes()
            inputStream.close()

            val sampleRate = 48000  // Ensure sample rate matches audio file
            val channels = 2  // Mono or Stereo

            // Start the audio player in C++ on the IO dispatcherif
            if(randomDelay != 0)
            createUriAudioPlayer(byteArray, sampleRate, channels, randomDelay+300)
            else
                createUriAudioPlayer(byteArray, sampleRate, channels, randomDelay)

        }
        if (randomDelay == 0) {
            noVib = true
            noVibration()
        }
        else {
            noReactionHandler()
        }
    }
    fun noReactionHandler(){
        lifecycleScope.launch {
            delay(4200)
            if (possible) {
                noVib = true
                handleDetection()
                sendTimeDifference(0)
                }
        }
    }

    fun noVibration(){
        lifecycleScope.launch {

            delay(3200) // Ajout d'un délai de 3200 ms
            possible = true
            handleDetection()
            sendTimeDifference(0)

        }
    }

    // trigger the restart
    suspend fun waitForRestart() {
        while(isAudioPlayerRunning() || fin){
           // delay(100);
        }
        try {
                delay(valuesInRange[runCount].toLong()+300) // Wait restart after rand delay
                Log.d("Restart", "Restarting after 1-second delay")
                runCount++

        } catch (e: Exception) {
            Log.e("Restart", "Error during restart delay", e)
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
        possible = true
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
        // Add data to the list

        if (possible && runCount>4 && csvDataList.size < maxRuns && (!noVib || timeDiff==0)) {
            csvDataList.add(
                Quadruple(
                    runCount,
                    booleanVector[runCount],
                    timeArray[equalDistributionValues[runCount]],
                    timeDiff
                )
            )
            possible = false
        }

        // Check if we've reached the roundCount
        if (csvDataList.size >= maxRuns-5) {
            showFilenameDialog()
        }
    }

    private fun writeCsvBatch(filename: String) {
        val directory = getExternalFilesDir(Environment.DIRECTORY_DOCUMENTS)
        val file = File(directory, "$filename.csv")

        try {
            FileWriter(file, true).use { writer ->
                // Write all data in csvDataList
                csvDataList.forEach { (count,booleanValue, timeValue, timeDiff) ->
                    writer.append("$count,$booleanValue,$timeValue,$timeDiff\n")
                }
            }
            Log.d("CSV", "Data written to $filename.csv")
            csvDataList.clear()  // Clear the list after writing
        } catch (e: IOException) {
            e.printStackTrace()
            Log.e("CSV", "Error writing data to CSV file")
        }
    }
    private fun moveButton(button: Button) {
        // Ensure the LayoutParams is of the correct type
        val layoutParams = button.layoutParams as? ViewGroup.MarginLayoutParams
        if (layoutParams != null) {
            // Change the margins to move the button
            layoutParams.setMargins(0, 1000, 0, 0) // Left, Top, Right, Bottom margins in pixels
            button.layoutParams = layoutParams
        }

        // Create a TextView dynamically
        val middleText = TextView(this).apply {
            text = "Tap Here"
            textSize = 24f
            setTextColor(Color.WHITE) // Set the text color to white
            textAlignment = TextView.TEXT_ALIGNMENT_CENTER

            // Set the custom font
            typeface = resources.getFont(R.font.robotolight)
        }

        // Set layout parameters for the TextView
        val rootLayout = findViewById<ViewGroup>(R.id.rootLayout) // Assuming rootLayout is the parent layout
        val textLayoutParams = ViewGroup.MarginLayoutParams(
            ViewGroup.LayoutParams.WRAP_CONTENT,
            ViewGroup.LayoutParams.WRAP_CONTENT
        )

        // Position the TextView in the center of the screen
        middleText.layoutParams = textLayoutParams
        middleText.x = (rootLayout.width / 2f) - (middleText.paint.measureText(middleText.text.toString()) / 2f)
        middleText.y = (rootLayout.height / 2f) - (middleText.textSize / 2f)

        // Add the TextView to the root layout
        rootLayout.addView(middleText)
    }



    private fun showFilenameDialog() {
        fin = true
        val builder = AlertDialog.Builder(this)
        builder.setTitle("ID dd mm L/R (dominant hand)")

        // Set up the input field
        val input = EditText(this)
        input.hint = "ID dd mm L/R (dominant hand)"
        builder.setView(input)
        builder.setCancelable(false)


        // Set up the buttons
        builder.setPositiveButton("OK", null) // Set to null for manual handling
        builder.setNegativeButton("Cancel") { dialog, _ ->
            Toast.makeText(this, "Filename is required to save the data.", Toast.LENGTH_SHORT).show()
            dialog.dismiss()
            showFilenameDialog() // Reopen the dialog
        }

        val dialog = builder.create()

        dialog.setOnShowListener {
            val positiveButton = dialog.getButton(AlertDialog.BUTTON_POSITIVE)
            positiveButton.setOnClickListener {
                val filename = input.text.toString().trim()
                if (filename.isNotEmpty()) {
                    writeCsvBatch(filename)
                    dialog.dismiss()
                } else {
                    input.error = "Filename cannot be empty."
                }
            }
        }

        dialog.show()
    }



    override fun onTouchEvent(event: MotionEvent): Boolean {
        if (event.action == MotionEvent.ACTION_DOWN) {
            val touchTime = System.currentTimeMillis()
            setLastTouchTime(touchTime)  // Notify C++ of the touch time
        }
        return super.onTouchEvent(event)
    }

}
