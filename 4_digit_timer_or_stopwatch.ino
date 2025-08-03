#include <SevSeg.h>

// assigning segments/digits of the display to the pins
const int d1 = 7, d2 = 6, d3 = 5, d4 = 8, a = 4, f = 3, b = 2, g = 9, c = 10, dp = 11, d = 12, e = 13, inputPin = A5;

int debounceDelay = 200;          // next tap will only be registered 200ms after previous
int taps = 0;                     // to count no. of taps
bool paused = false;              // to manage pause/cancellation
unsigned long lastTappedTime = millis();     // when button was last tapped
unsigned long firstTappedTime;    // when button was first tapped
SevSeg sevseg;                    // instantiate a seven segment controller object
static int waitTimer = 2000;      // how long is ms to wait after first tap
unsigned long timer;      // to compare with last time digit was changed
static int seconds = 1;                     // to count how many seconds passed
static int state = 0;                       // to countdown or countup, 1 - countdown, 2 - countup
int userInput;                    // number user inputs

void setup() {
  // initailizations for sevseg counter
  byte numDigits = 4;
  byte digitPins[] = {d1, d2, d3, d4};
  byte segmentPins[] = {a, b, c, d, e, f, g, dp};
  bool resistorsOnSegments = true; // 'false' means resistors are on digit pins
  byte hardwareConfig = COMMON_CATHODE; // See README.md for options
  bool updateWithDelays = false; // Default 'false' is Recommended
  bool leadingZeros = false; // Use 'true' if you'd like to keep the leading zeros
  bool disableDecPoint = false; // Use 'true' if your decimal point doesn't exist or isn't connected

  sevseg.begin(hardwareConfig, numDigits, digitPins, segmentPins, resistorsOnSegments,
  updateWithDelays, leadingZeros, disableDecPoint);
  sevseg.setNumber(8888);
  sevseg.setBrightness(90);

  // my additions
  pinMode(inputPin, INPUT);
  Serial.begin(9600);
}

/* @purpose - to check and clear serial buffer
   @reason? - had an issue previously where Serial.available() would not be empty in next loop with no user input.
   This would make Serial.availabe() == 0, result in true and not wait for user input. */
void clearSerialBuffer() {
  while (Serial.available()) {
    Serial.read();  // Read and discard one byte of data from the buffer
  }
}

void loop() {
  // if button is pressed for the first time
  if(analogRead(inputPin) && !taps && millis() - lastTappedTime > debounceDelay){
    lastTappedTime = millis();
    firstTappedTime = millis();
    taps++;
    // wait for more taps within timer activated after first tap
    while(millis() - firstTappedTime <= waitTimer){
      if(analogRead(inputPin) && millis() - lastTappedTime > debounceDelay){
        lastTappedTime = millis();
        taps++;
      }
      // keep displaying number on display
      sevseg.refreshDisplay();
    }
    Serial.print(taps); Serial.println(" tap(s)");
    if(taps >= 3) taps = 0;
    userInput = 0;            // to reset and ask for user input after selecting state
    seconds = 1;              
    clearSerialBuffer();      // clear any data in serial buffer to make sure previous loops input don't interfere

    // ask for user input after state is selected & no input was given before
    if(Serial.available() == 0 && taps == 1){
      Serial.print("Count up to: ");
      while(Serial.available() == 0){ sevseg.refreshDisplay(); }
      userInput = Serial.parseInt();
      Serial.println(userInput);
    } else if(Serial.available() == 0 && taps == 2){
      Serial.print("Count down from: ");
      while(Serial.available() == 0){ sevseg.refreshDisplay(); }
      userInput = Serial.parseInt();
      Serial.println(userInput);
    }

    timer = millis();

    // 4 digit display  can only handle 0 - 9999
    if(userInput <= 0 && userInput > 10000){
      Serial.println("Please input postive integers only.");
      taps = 0;
    }
  }

  // to pause/unpause or cancel the timer/stopwatch
  if(taps && analogRead(inputPin) && millis() - lastTappedTime > debounceDelay){
    lastTappedTime = millis();
    paused = true;
    Serial.println("Paused");
    // pause
    while(paused){
      // cancel if 2nd tap within 600ms else resume
      if(analogRead(inputPin) && (millis() - lastTappedTime > debounceDelay) && (millis() - lastTappedTime < 600)){
        taps = 0;
        paused = false;
        lastTappedTime = millis();
        sevseg.setNumber(8888);
        Serial.println("Cancelled");
      } else if (analogRead(inputPin) && (millis() - lastTappedTime > debounceDelay)){
        paused = false;
        timer = millis();
        lastTappedTime = millis();
        Serial.println("Resume");
      }
      sevseg.refreshDisplay();
    }
  }

  /* if state is 'countup' and count is still counting up to time set by user
    else if state is 'countdown' and user input is still counting down to 0
    else if state is 'countup' and count has reached set time set by user
    else if state is 'countdown' and count has finished counting down */
  if (millis() - timer >= 1000 && taps == 1 && seconds <= userInput) {
    timer += 1000;
    sevseg.setNumber(seconds, 0);
    seconds++;
  } else if (millis() - timer >= 1000 && taps == 2 && userInput >= 0){
    timer += 1000;
    sevseg.setNumber(userInput, 0);
    userInput--;
  } else if(taps == 1 && seconds > userInput){
    Serial.println("Ta daaaa!");
    // wait 2 seconds before resetting display
    while(millis() - timer < 2000){
      sevseg.refreshDisplay();
    }
    sevseg.setNumber(8888);
    taps = 0;
  } else if(taps == 2 && userInput < 0){
    Serial.println("Ta daaaa!");
    // wait 2 seconds before resetting display
    while(millis() - timer < 2000){
      sevseg.refreshDisplay();
    }
    sevseg.setNumber(8888);
    taps = 0;
  }
  sevseg.refreshDisplay(); // Must run repeatedly
}
