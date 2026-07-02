/*
  Programa para colocar un servo a un ángulo fijo.
*/

#include <Servo.h>
#define N   0   // Ángulo al que se desee colocar al servo
#define PIN 9

Servo myservo;  // create servo object to control a servo

void setup() {
  myservo.attach(PIN);  // attaches the servo on pin 9 to the servo object
}

void loop() {
  myservo.write(N);         // sets the servo position according to the scaled value
  delay(500);                // waits for the servo to get there
}
