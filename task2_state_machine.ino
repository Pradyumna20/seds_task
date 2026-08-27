/*
SEDS BPHC Avionics Induction 2026-2027 - Task 2: Keeping Watch Over Odysseus
Name: Pradyumna Pathak
ID: 2025AAPS0291H
*/

#include <Wire.h>
#include <Adafruit_LiquidCrystal.h>


const int TRIG_PIN = 9;
const int ECHO_PIN = 10;
const int LIGHT_PIN = A0;
const int BUTTON_PIN = 2;
const int LED_PIN = 6;
const int BUZZER_PIN = 7;

/*
I originally used the LiquidCrystal_I2C library since thats what most
tutorials use, but Tinkercad has a bug where the PCF8574-based LCD type
just shows nothing even when everything is wired right. So instead I
switched the LCD component's Type to MCP23008-based and used the
Adafruit_LiquidCrystal library instead, which actually works in Tinkercad.
address 0x20 is whatever the LCD component shows on its own panel.
*/
Adafruit_LiquidCrystal lcd(0x20);

// thresholds straight from the task sheet
const int DISTANCE_THRESHOLD_CM = 100; // charybdis: distance reads below this

/*
storm triggers when light reads below this number. I first tried reading
the light level once at startup and using half of that as the threshold,
but that broke because Tinkercad's simulated light sensor only goes from
about 54 to 900, and depending on where the slider happened to be sitting
when I hit Start Simulation, half of that could fall below the sensor's
own minimum (54), making storm impossible to ever trigger. So instead I
just picked 477, which is the middle of that real 54 to 900 range, and
it doesn't depend on the sensor's starting position at all anymore.
*/
const int LIGHT_THRESHOLD = 477;

// how long the ship can sit in danger before it becomes wrecked
const unsigned long WRECK_TIME_MS = 5000;
const unsigned long BLINK_INTERVAL_MS = 250; // how fast the LED blinks during a storm

/*
1) all the states the ship can be in. using an enum instead of plain
text means comparing states in the code below is just comparing
numbers, not comparing strings.
*/
enum ShipState { OPEN_SEA, ANCHOR_DROPPED, STORM, CHARYBDIS, WRECKED };
ShipState currentState = OPEN_SEA; // ship always starts here

unsigned long dangerStartTime = 0; // when I entered the current STORM/CHARYBDIS
unsigned long lastBlinkTime = 0;   // last time I flipped the LED, for blinking without delay()
bool ledIsOn = false;

bool buttonWasPressed = false; // so a held down button only counts once

/*
these are forward declarations. loop() below calls these functions
before they're actually defined further down in the file, and turns out
Tinkercad's compiler doesn't figure that out on its own like the real
Arduino IDE does (tried out there), so I have to tell it these functions exist upfront.
*/
int readDistanceCm();
bool wasButtonJustPressed();
void updateState(bool anchorButtonPressed, bool isStormy, bool isNearCharybdis);
void updateOutputs();
void showStateOnLcd();
String stateName(ShipState state);

void setup() {
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP); // pressed = LOW, released = HIGH
  pinMode(LED_PIN, OUTPUT);
  pinMode(BUZZER_PIN, OUTPUT);

  lcd.begin(16, 2);
  lcd.setBacklight(HIGH); 
}

void loop() {
  bool anchorButtonPressed = wasButtonJustPressed();
  int distanceCm = readDistanceCm();
  int lightLevel = analogRead(LIGHT_PIN);
  bool isStormy = lightLevel < LIGHT_THRESHOLD;
  bool isNearCharybdis = distanceCm < DISTANCE_THRESHOLD_CM;

  updateState(anchorButtonPressed, isStormy, isNearCharybdis);
  updateOutputs();
  showStateOnLcd();
}

/*
2) reads how far away the nearest object is using the ultrasonic
distance sensor. I send out a short pulse and time how long it takes to
bounce back, then convert that time into a distance in cm.
*/
int readDistanceCm() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  // 30000 microsecond timeout so this doesn't freeze if nothing is in range
  long travelTimeMicroseconds = pulseIn(ECHO_PIN, HIGH, 30000);
  int distanceCm = travelTimeMicroseconds / 58; // standard HC-SR04 formula
  return distanceCm;
}

/*
3) checks the push button, and only counts it once per press instead of
once per loop while its held down, so tapping it toggles the anchor
cleanly instead of flickering between states.
*/
bool wasButtonJustPressed() {
  bool isPressedNow = (digitalRead(BUTTON_PIN) == LOW);
  bool justPressed = isPressedNow && !buttonWasPressed;
  buttonWasPressed = isPressedNow;
  return justPressed;
}

/*
4) the actual state machine. given what just happened, like a button
press or a storm or charybdis, this decides what state the ship should
be in next.
*/
void updateState(bool anchorButtonPressed, bool isStormy, bool isNearCharybdis) {
  if (currentState == WRECKED) {
    return; // game over, nothing undoes this except restarting the sim
  }

  // the button always toggles the anchor first no matter what danger
  // the ship is currently in, since the anchor protects from anything
  if (anchorButtonPressed) {
    if (currentState == ANCHOR_DROPPED) {
      currentState = OPEN_SEA; // raising the anchor
    } else {
      currentState = ANCHOR_DROPPED; // dropping it also resets any danger timer
    }
    return;
  }

  if (currentState == ANCHOR_DROPPED) {
    return; // safe, sensors are ignored until the anchor is raised again
  }

  /*
  precedence rule, the timer belongs
  to "being in danger continuously", not to whichever specific danger is
  currently active. so if im in STORM and charybdis also becomes true, I
  stay labelled STORM and ignore charybdis, same as before. but if the
  storm then ends while charybdis is STILL tru I don't go back to
  OPEN_SEA, I switch the label to CHARYBDIS and keep counting from the
  same dangerStartTime, since I never actually left danger. only if
  neither condition is true anymore do I actually reset back to OPEN_SEA.
  */
  if (currentState == STORM) {
    if (isStormy) {
      // still stormy, ignore charybdis, timer keeps running from before
    } else if (isNearCharybdis) {
      currentState = CHARYBDIS; // storm ended but still in danger, switch label, dont reset timer
    } else {
      currentState = OPEN_SEA; // no danger left at all
      return;
    }
    if (millis() - dangerStartTime >= WRECK_TIME_MS) {
      currentState = WRECKED;
    }
    return;
  }

  if (currentState == CHARYBDIS) {
    if (isNearCharybdis) {
      // still near charybdis, ignore storm, timer keeps running from before
    } else if (isStormy) {
      currentState = STORM; // charybdis cleared but still in danger, switch label, dont reset timer
    } else {
      currentState = OPEN_SEA; // no danger left at all
      return;
    }
    if (millis() - dangerStartTime >= WRECK_TIME_MS) {
      currentState = WRECKED;
    }
    return;
  }

  // only reachable when currentState is OPEN_SEA, checking if a new danger starts.
  // if both sensors trip on the exact same loop, storm wins the tie-break
  if (isStormy) {
    currentState = STORM;
    dangerStartTime = millis();
  } else if (isNearCharybdis) {
    currentState = CHARYBDIS;
    dangerStartTime = millis();
  }
}

/*
5) turns the LED and buzzer on or off to match the current state. the
LED blinks during a storm instead of just staying on, using millis() so
the rest of the program like the button and sensors dont freeze while
it blinks.
*/
void updateOutputs() {
  if (currentState == STORM) {
    if (millis() - lastBlinkTime >= BLINK_INTERVAL_MS) {
      ledIsOn = !ledIsOn;
      lastBlinkTime = millis();
    }
    digitalWrite(LED_PIN, ledIsOn ? HIGH : LOW);
  } else {
    digitalWrite(LED_PIN, LOW);
    ledIsOn = false;
  }

  digitalWrite(BUZZER_PIN, currentState == CHARYBDIS ? HIGH : LOW);
}

/*
6) prints the current state's name on the LCD screen so I can see
whats happening without watching the ship directly. I only redraw when
the state actually changes, since redrawing every single loop was
overkill and just risks flickering the screen for no reason.
*/
void showStateOnLcd() {
  static ShipState lastShownState = WRECKED; // different from the real start state so the first loop still prints
  if (currentState == lastShownState) {
    return; // state hasnt changed since last loop, skip rewriting the screen
  }
  lastShownState = currentState;

  lcd.clear();
  lcd.setCursor(0, 0);
  lcd.print(stateName(currentState));
}

String stateName(ShipState state) {
  if (state == OPEN_SEA) return "OPEN SEA";
  if (state == ANCHOR_DROPPED) return "ANCHOR DROPPED";
  if (state == STORM) return "STORM";
  if (state == CHARYBDIS) return "CHARYBDIS";
  return "WRECKED";
}
