
// Compile with ESP32 dev module 80MHz / 4M flash

// Possible PWM GPIO pins on the ESP32: 0(used by on-board button),2,4,5(used by on-board LED),12-19,21-23,25-27,32-33 
// Possible PWM GPIO pins on the ESP32-S2: 0(used by on-board button),1-17,18(used by on-board LED),19-21,26,33-42
// Possible PWM GPIO pins on the ESP32-S3: 0(used by on-board button),1-21,35-45,47,48(used by on-board LED)
// Possible PWM GPIO pins on the ESP32-C3: 0(used by on-board button),1-7,8(used by on-board LED),9-10,18-21

#include <WiFi.h>
#include <WiFiClient.h>
#include <WiFiUdp.h>
// light OSC parser / Micro OSC
#include <MicroOscUdp.h>
#include <ESP32Servo.h>


const char *ssid = "riot-PIP-1";          // Change this to your WiFi SSID
const char *password = "";  // Change this to your WiFi password

const int udpPort = 9999;
const int lowestPin = 2;      // Those who have PWM
const int highestPin = 33;

const int servoPin = 32;

int servoMin = 610;       // SG90 micro servos use those boundaries
int servoMax = 2400;
bool tapFinger = false;
int tapPosition = 5;    // degrees
int tapDepth = 15;     // degrees
int tapDuration = 100;  // ms

#define MAX_HUMAN_RESPONSE_DELAY    1500     // ms
#define MIN_HUMAN_RESPONSE_DELAY    100     // ms

int whenToTap;

WiFiUDP configPacket;
IPAddress defaultIP(192, 168, 1, 40);
MicroOscUdp<1024> oscUdp(&configPacket, defaultIP, udpPort);
Servo myservo;

void receivedOscMessage( MicroOscMessage& message);
void tap();


void setup() {
  Serial.setDebugOutput(false);   // Ensures that Serial.printf doesn't locks when CDC port is closed
  Serial.begin(115200);
  while (!Serial) {
    delay(100);
  }

  // We start by connecting to a WiFi network

  Serial.println();
  Serial.println("******************************************************");
  Serial.print("Connecting to ");
  Serial.println(ssid);

  WiFi.begin(ssid, password);

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("");
  Serial.println("WiFi connected");
  Serial.println("IP address: ");
  Serial.println(WiFi.localIP());

  // Allow allocation of all timers
  ESP32PWM::allocateTimer(0);
  ESP32PWM::allocateTimer(1);
  ESP32PWM::allocateTimer(2);
  ESP32PWM::allocateTimer(3);
 
  myservo.setPeriodHertz(50); // standard 50 hz servo
  myservo.attach(servoPin, servoMin, servoMax); // Attach the servo after it has been detatched
  myservo.write(tapPosition);

  // Open the service port to talk to the module (config, calibration)
  configPacket.begin(udpPort);    // remote control packets are on the same port as dest port

  randomSeed(millis() + micros());    /// Wifi connection time should induce some (slight) variance there
}

void loop() {

  //switch(fingerStageMachine)

  if(tapFinger && (millis() > whenToTap)) {
    tap();
    tapFinger = false; 
  }

  oscUdp.receiveMessages( receivedOscMessage );
  
}

void tap() {
  myservo.write(tapPosition + tapDepth);
  delay(tapDuration);
  myservo.write(tapPosition);
}

void receivedOscMessage( MicroOscMessage& message) {

  if ( message.fullMatch("/tap", "i") ) {
    int32_t firstArgument = message.nextAsInt();
    firstArgument = constrain(firstArgument, 0, 20000);
    whenToTap = millis() + firstArgument;
    tapFinger = true;
    Serial.printf("DEBUG OSC /tap in %dms\n", firstArgument);
  }
  else if( message.fullMatch("/random", "i") ) {    // argument provided is the time stamp of when audio stimuli will occur from now
    int32_t firstArgument = message.nextAsInt();
    uint32_t rnd = random(MIN_HUMAN_RESPONSE_DELAY, MAX_HUMAN_RESPONSE_DELAY);
    firstArgument = constrain(firstArgument, 0, 60000);
    whenToTap = millis() + firstArgument + rnd;
    tapFinger = true;
    Serial.printf("DEBUG OSC /random %d - Tap in %dms\n", firstArgument, firstArgument + rnd);
  }
  else if( message.fullMatch("/pos", "i") ) {
    int32_t firstArgument = message.nextAsInt();
    firstArgument = constrain(firstArgument, 0, 180);   // pos of servo in degrees
    myservo.write(firstArgument);
    tapPosition = firstArgument;
    Serial.printf("DEBUG OSC /pos %d\n", tapPosition);
  }
  else if( message.fullMatch("/depth", "i") ) {
    int32_t firstArgument = message.nextAsInt();
    firstArgument = constrain(firstArgument, 0, 180);   // touch position of servo in degrees
    tapDepth = firstArgument;
    myservo.write(tapPosition + tapDepth);
    Serial.printf("DEBUG OSC /pos %d\n", tapPosition + tapDepth);
  }
  else if( message.fullMatch("/duration", "i") ) {
    int32_t firstArgument = message.nextAsInt();
    firstArgument = constrain(firstArgument, 0, 500);   // duration of tap in ms
    tapDuration = firstArgument;
    tap();
    Serial.printf("DEBUG OSC /duration %d\n", tapDuration);
  }

  else {
    Serial.printf("[RX] Wrong OSC syntax\n");
  }

}


 
