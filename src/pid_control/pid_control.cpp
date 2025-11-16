#include <Arduino.h>

const int motorPin1 = D5;   // Motor direction 1 (PWM)
const int motorPin2 = D6;   // Motor direction 2 (PWM)
const int potPin    = A7;   // Feedback potentiometer (position)
const int kpPotPin  = A0;   // Potentiometer to adjust Kp

float Kp = 2.2;
float Ki = 0.7;
float Kd = 0.3;

const float Kp_min = 0.05;
const float Kp_max = 1.2;

const float maxAngle = 180.0;   // Max rotation in degrees
const int potMin = 0;           // Analog value for 0°
const int potMax = 1023;        // Analog value for 180°

float targetAngle = 0.0;
float currentAngle = 0.0;
float error = 0, prevError = 0;
float integral = 0;
unsigned long prevTime = 0;

void setup() {
  Serial.begin(115200);
  pinMode(motorPin1, OUTPUT);
  pinMode(motorPin2, OUTPUT);

  analogWrite(motorPin1, 0);
  analogWrite(motorPin2, 0);

  prevTime = millis();      // avoid huge delta on first loop

  Serial.println("PID Motor Control Initialized");
  Serial.println("Type target angle (0 - 180) then Enter.");
  Serial.println("Kp adjustable via pot on A0.");
}

bool stringHasDigit(const String &s) {
  for (unsigned int i = 0; i < s.length(); ++i) {
    char c = s.charAt(i);
    if (isDigit(c)) return true;
  }
  return false;
}

void loop() {
  if (Serial.available()) {
    String line = Serial.readStringUntil('\n');
    line.trim();
    if (line.length() > 0 && stringHasDigit(line)) {
      float val = line.toFloat();
      if (val >= 0.0 && val <= maxAngle) {
        targetAngle = val;
        Serial.print("New target angle set to: ");
        Serial.println(targetAngle);
        // reset integrator to avoid large integral windup when starting a new move
        integral = 0;
        prevError = 0;
      } else {
        Serial.print("Ignored value (out of range 0-");
        Serial.print(maxAngle);
        Serial.println(").");
      }
    } else {
    }
  }

  int potValue = analogRead(potPin);
  potValue = constrain(potValue, potMin, potMax);
  currentAngle = (float)(potValue - potMin) * (maxAngle / (float)(potMax - potMin));
  currentAngle = constrain(currentAngle, 0.0, maxAngle);

  int kpRaw = analogRead(kpPotPin);
  Kp = ((float)kpRaw / 1023.0) * (Kp_max - Kp_min) + Kp_min;

  unsigned long currentTime = millis();
  float deltaTime = (currentTime - prevTime) / 1000.0;  
  if (deltaTime <= 0.0) deltaTime = 0.001; 
  prevTime = currentTime;

  error = targetAngle - currentAngle;
  integral += error * deltaTime;
  const float integralMax = 500.0;  // anti-windup: clamp integral
  if (integral > integralMax) integral = integralMax;
  if (integral < -integralMax) integral = -integralMax;

  float derivative = (error - prevError) / deltaTime;
  float output = Kp * error + Ki * integral + Kd * derivative;
  prevError = error;

  int pwm = (int)constrain(abs(output), 0, 255);

  const float deadband = 0.8; // degrees tolerance before stopping
  if (error > deadband) {
    analogWrite(motorPin1, pwm);
    analogWrite(motorPin2, 0);
  } else if (error < -deadband) {
    analogWrite(motorPin1, 0);
    analogWrite(motorPin2, pwm);
  } else {
    analogWrite(motorPin1, 0);
    analogWrite(motorPin2, 0);
  }

  Serial.print("Target: ");
  Serial.print(targetAngle, 2);
  Serial.print(" | Current: ");
  Serial.print(currentAngle, 2);
  Serial.print(" | Err: ");
  Serial.print(error, 2);
  Serial.print(" | PWM: ");
  Serial.print(pwm);
  Serial.print(" | Ki: ");
  Serial.println(Ki, 3);

  delay(50);
}