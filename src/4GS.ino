
#include <SoftwareSerial.h>
#include <DFRobotDFPlayerMini.h>

// Joystick pins
int xPin = A0;
int yPin = A1;
int switchPin = 10;

// LED pins
int greenLED = 2;
int redLED = 3;
int blueLED = 4;
int yellowLED = 5;

// DFPlayer BUSY pin
int busyPin = 6;

// Current gear
int currentGear = 0;

// LED timing (milliseconds)
unsigned long redInterval = 2000;
unsigned long redDuration = 100;
unsigned long redOffDuration = 100;
unsigned long flashInterval = 100;

// Timer variables
unsigned long idleStart = 0;
unsigned long soundStart = 0;

bool waitingForSound = false;
bool wasPlaying = false;

// Joystick thresholds
int upperThreshold = 800;
int lowerThreshold = 200;

// Switch state
int previousSwitchState = HIGH;

// DFPlayer
SoftwareSerial mySerial(9, 11); // RX, TX
DFRobotDFPlayerMini myDFPlayer;

void setup() {

  mySerial.begin(9600);
  Serial.begin(9600);

  // LED outputs
  pinMode(greenLED, OUTPUT);
  pinMode(redLED, OUTPUT);
  pinMode(blueLED, OUTPUT);
  pinMode(yellowLED, OUTPUT);

  // Inputs
  pinMode(switchPin, INPUT_PULLUP);
  pinMode(busyPin, INPUT);

  // Initialize DFPlayer
  if (!myDFPlayer.begin(mySerial)) {
    Serial.println("DFPlayer not detected");
    while(true);
  }

  Serial.println("DFPlayer ready!");

  // Startup / neutral
  currentGear = 0;

  digitalWrite(greenLED, HIGH);
  playSound(currentGear);

  delay(6000);

  digitalWrite(greenLED, LOW);

  // Start in gear 1
  currentGear = 1;
  playSound(currentGear);
}

void loop() {

  int xVal = analogRead(xPin);
  int yVal = analogRead(yPin);
  int newGear = currentGear;

  // Upshift
  if(currentGear == 1 && xVal > upperThreshold) {
    newGear = 2;
  }
  else if(currentGear == 2 && yVal < lowerThreshold) {
    newGear = 3;
  }
  else if(currentGear == 3 && xVal < lowerThreshold) {
    newGear = 4;
  }

  // Downshift
  int switchState = digitalRead(switchPin);

  if(switchState == LOW &&
     previousSwitchState == HIGH) {

    if(currentGear > 1) {
      newGear = currentGear - 1;
    }
  }

  previousSwitchState = switchState;

  // Check if gear changed
  if(newGear != currentGear) {

    currentGear = newGear;

    Serial.print("Current gear: ");
    Serial.println(currentGear);

    playSound(currentGear);
  }

  // Continuously update LEDs
  updateLEDs();
}

// LED control function
void updateLEDs() {

  unsigned long now = millis();

  // LOW means the DFPlayer is playing audio
  bool soundPlaying = digitalRead(busyPin) == LOW;

  // Wait for the audio to begin
  if(soundPlaying) {
    waitingForSound = false;
  }

  // Stop waiting after one second
  if(now - soundStart >= 1000) {
    waitingForSound = false;
  }

  bool active = soundPlaying || waitingForSound;

  digitalWrite(greenLED, LOW);

  // While sound is playing
  if(active) {

    digitalWrite(redLED, LOW);

    // Alternate blue and yellow LEDs
    bool flashState =
      ((now - soundStart) / flashInterval) % 2 == 0;

    digitalWrite(blueLED, flashState);
    digitalWrite(yellowLED, !flashState);

    wasPlaying = true;
  }

  // After sound finishes
  else {

    digitalWrite(blueLED, LOW);
    digitalWrite(yellowLED, LOW);

    // Restart red LED sequence
    if(wasPlaying) {

      idleStart = now;
      wasPlaying = false;
    }

    // Duration of one complete flash
    unsigned long flashTime =
      redDuration + redOffDuration;

    // Duration of all flashes in the current gear
    unsigned long sequenceTime =
      currentGear * flashTime;

    // Complete cycle, including pause
    unsigned long cycleTime =
      sequenceTime + redInterval;

    unsigned long elapsed =
      (now - idleStart) % cycleTime;

    // Flash red LED once for each gear number
    bool redState =
      elapsed < sequenceTime &&
      elapsed % flashTime < redDuration;

    digitalWrite(redLED, redState);
  }
}

// DFPlayer sound control
void playSound(int currentGear) {

  int track;

  if(currentGear == 0) {

    myDFPlayer.volume(30);
    track = 5;
  }
  else {

    myDFPlayer.volume(25);
    track = currentGear;
  }

  // Turn off red LED before playing audio
  digitalWrite(redLED, LOW);

  myDFPlayer.play(track);

  soundStart = millis();
  waitingForSound = true;
}
