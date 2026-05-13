/*
* Name: Brandbil
* Author: Lucas Melander Hita
* Date: 2026-05-13
* Description:
* Its an automatic car that when activated its going to look after a flame
* and then its going to throw water at it.
*/

#include <Servo.h>
#include <Adafruit_NeoPixel.h>

#define SERVO_PIN         9
#define FLAME_SENSOR_PIN  A0
#define RELAY_PIN         2
#define NEOPIXEL_PIN      6
#define NEOPIXEL_COUNT    24
#define LEFT_MOTOR        3
#define RIGHT_MOTOR       5
#define SWEEP_SPEED       15
#define SWEEP_MIN         10
#define SWEEP_MAX         170
#define PUMP_TIME         4000
#define FLAME_THRESHOLD   500

Servo scanServo;
Adafruit_NeoPixel ring(NEOPIXEL_COUNT, NEOPIXEL_PIN, NEO_GRB + NEO_KHZ800);

int  servoAngle     = 90;
int  servoDirection = 1;
bool flameDetected  = false;
int  flameAngle     = 90;

void stopMotors();
void setRingColor(uint8_t r, uint8_t g, uint8_t b);
void turnLeft();
void turnRight();
void sweepServo();
void handleFlame();

/*
* This function sets up all the pins and components when the robot starts.
* It centers the servo, turns off the pump, stops the motors and sets
* the NeoPixel ring to green to show the robot is ready.
* Parameters: None
* Returns: None
*/
void setup() {
  Serial.begin(9600);
  scanServo.attach(SERVO_PIN);
  scanServo.write(90);
  delay(1000);

  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, HIGH);

  pinMode(LEFT_MOTOR,  OUTPUT);
  pinMode(RIGHT_MOTOR, OUTPUT);
  stopMotors();

  ring.begin();
  ring.show();
  setRingColor(0, 180, 0);

  delay(1000);
  Serial.println("=== Flame Detection System ONLINE ===");
}

/*
* This function runs continuously and checks if a flame is detected.
* While no flame is found it keeps sweeping the servo left and right.
* When a flame is detected it saves the angle and calls handleFlame.
* Parameters: None
* Returns: None
*/
void loop() {
  if (!flameDetected) {
    sweepServo();
    int flameValue = analogRead(FLAME_SENSOR_PIN);

    if (flameValue < FLAME_THRESHOLD) {
      flameDetected = true;
      flameAngle = servoAngle;
      Serial.print("FLAME DETECTED at angle: ");
      Serial.println(flameAngle);
      handleFlame();
    }
  }
}

/*
* This function makes the servo move the flame sensor from side to side.
* It sweeps between SWEEP_MIN and SWEEP_MAX degrees continuously.
* Parameters: None
* Returns: None
*/
void sweepServo() {
  servoAngle += servoDirection;
  if (servoAngle >= SWEEP_MAX) servoDirection = -1;
  if (servoAngle <= SWEEP_MIN) servoDirection =  1;
  scanServo.write(servoAngle);
  delay(SWEEP_SPEED);
}

/*
* This function handles everything when a flame is detected.
* It turns the robot so the pump faces the flame, then activates
* the pump for PUMP_TIME milliseconds to extinguish it.
* Has a 5 second timeout in case the flame is lost during turning.
* Parameters: None
* Returns: None
*/
void handleFlame() {
  scanServo.write(flameAngle);
  setRingColor(255, 50, 0);
  delay(300);

  bool turningLeft = (flameAngle >= 90);

  if (turningLeft) {
    Serial.println("Flame on RIGHT, turning left...");
  } else {
    Serial.println("Flame on LEFT, turning right...");
  }

  unsigned long startTime = millis();

  while (true) {

    if (millis() - startTime > 5000) {
      stopMotors();
      Serial.println("Timeout! Resuming scan...");
      break;
    }

    int flameValue = analogRead(FLAME_SENSOR_PIN);

    if (flameValue >= FLAME_THRESHOLD) {
      stopMotors();
      Serial.println("Flame lost, stopping...");
      break;
    }

    if (servoAngle < 160) {
      if (turningLeft) {
        turnLeft();
      } else {
        turnRight();
      }
      servoAngle += 2;
      servoAngle = constrain(servoAngle, SWEEP_MIN, SWEEP_MAX);
      scanServo.write(servoAngle);
      Serial.print("Servo: ");
      Serial.println(servoAngle);

    } else {
      stopMotors();
      Serial.println("Pump facing flame! Activating pump...");
      break;
    }

    if (analogRead(FLAME_SENSOR_PIN) < FLAME_THRESHOLD) {
      flameAngle = servoAngle;
    }

    delay(30);
  }

  Serial.println("PUMP ON");
  setRingColor(0, 0, 255);
  digitalWrite(RELAY_PIN, LOW);
  delay(PUMP_TIME);
  digitalWrite(RELAY_PIN, HIGH);
  Serial.println("PUMP OFF");

  delay(1000);
  flameDetected = false;
  servoAngle = 90;
  scanServo.write(90);
  setRingColor(0, 180, 0);
  Serial.println("Resuming scan...");
}

/*
* This function turns the robot to the left.
* It stops the left motor and runs the right motor forward.
* Parameters: None
* Returns: None
*/
void turnLeft() {
  digitalWrite(LEFT_MOTOR,  LOW);
  digitalWrite(RIGHT_MOTOR, HIGH);
}

/*
* This function turns the robot to the right.
* It runs the left motor forward and stops the right motor.
* Parameters: None
* Returns: None
*/
void turnRight() {
  digitalWrite(LEFT_MOTOR,  HIGH);
  digitalWrite(RIGHT_MOTOR, LOW);
}

/*
* This function stops both motors completely.
* Parameters: None
* Returns: None
*/
void stopMotors() {
  digitalWrite(LEFT_MOTOR,  LOW);
  digitalWrite(RIGHT_MOTOR, LOW);
}

/*
* This function sets all LEDs on the NeoPixel ring to a given color.
* Parameters: r = red value (0-255), g = green value (0-255), b = blue value (0-255)
* Returns: None
*/
void setRingColor(uint8_t r, uint8_t g, uint8_t b) {
  for (int i = 0; i < NEOPIXEL_COUNT; i++) {
    ring.setPixelColor(i, ring.Color(r, g, b));
  }
  ring.show();
}