#include <Arduino.h>
#include <BleCombo.h>

BleComboKeyboard bleComboKeyboard("JackMouse", "Grotts-and-Sons", 100);

const uint8_t XYJcnt = 2;                   // number of analog joysticks
uint8_t XYJpins[] = {33, 34};               // analog joystick pin
int16_t samples[] = {0, 0};                 // holds sum of our samples for calculating the average midpoint
int16_t midPoints[] = {0, 0};               // find the middle value the joysticks are sitting at on startup

#define THH 160                             // Joystick threshold, distance from center 
#define JDV 25                              // Joystick Division Value scalar to slow down mouse moves

#define LORANGE 1200                        // Joystick lower than this is the slowest range for mouse
#define HIRANGE 1800                        // Joystick higher than this is the fastest range for mouse
#define LOFACTOR 4                          // Joystick lower range slowness divisor (used to slow down the mouse when joystick is near center)
#define HIFACTOR 4                          // Joystick higher range slowness multiplier (used to speed up the mouse when joystick is near outer ranges)

unsigned long mouseTime = 0;                // track the time since the last mouse movement
const long mouseWaitTime = 50;              // delay to wait before triggering another mouse event

void setup() {
  Serial.begin(115200);
  Serial.println("Starting!");

  Mouse.begin();
  
  for(uint8_t i=0; i<XYJcnt; i++) pinMode(XYJpins[i], INPUT);

  // Sample joysticks at start up, assume they are at the center
  int sampleSize = 100;
  for (int i = 0; i < sampleSize; i ++) {
    for (int j = 0; j < XYJcnt; j++) {
      samples[j] += analogRead(XYJpins[j])-2048; // Subtract 2048 to center analog values over zero
    }
  }

  // Calculate the average of the samples and use that as the center value
  Serial.printf("Midpoints: ");
  for (int j = 0; j < XYJcnt; j++) {
    midPoints[j] = samples[j]/sampleSize;
    Serial.printf("%d ", midPoints[j]);
  }
  Serial.println();
}

void loop() {
  uint8_t reading = 0;                                    // value read from the current key digital pin
  unsigned long currentTime = millis();                   // get the current time of the chip clock

  int16_t YY = analogRead(XYJpins[0])-2048-midPoints[0];  // Joystick Horizontal (X) axis
  int16_t YX = analogRead(XYJpins[1])-2048-midPoints[1];  // Joystick Vertical   (Y) axis

  int8_t signYX = -1 * ((YX == 0) ? 0 : YX/abs(YX));      // calculate sign +/-, avoid DIVBYZERO and allow flipping direction
  int8_t signYY = +1 * ((YY == 0) ? 0 : YY/abs(YY));      // calculate sign +/-, avoid DIVBYZERO and allow flipping direction
  
  if(((abs(YX) > THH) || (abs(YY) > THH)) && (currentTime - mouseTime >= mouseWaitTime)){ // if joysticks are active
    if((abs(YX) < LORANGE)) YX/=LOFACTOR;                 // in the middle of the joystick range, reduce speed by a factor of 2 or so
    if((abs(YY) < LORANGE)) YY/=LOFACTOR;                 // in the middle of the joystick range, reduce speed by a factor of 2 or so
    if((abs(YX) > HIRANGE)) YX*=HIFACTOR;                 // in the outside of the joystick range, increase speed by a factor of 2 or so
    if((abs(YY) > HIRANGE)) YY*=HIFACTOR;                 // in the outside of the joystick range, increase speed by a factor of 2 or so

    Serial.printf("Mouse YX:%i:%i, YY:%i:%i\n", YX, signYX * abs(YX)/JDV, YY, signYY * abs(YY)/JDV);
    Mouse.move(signYX * abs(YX)/JDV, signYY * abs(YY)/JDV);         // use scroll wheel with XY axis
    mouseTime = currentTime;
  }
}
