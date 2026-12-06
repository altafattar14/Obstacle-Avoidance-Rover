#include <Wire.h>
#include <Adafruit_PWMServoDriver.h>

Adafruit_PWMServoDriver pwm(0x40);
#define SERVO_FREQ 50
#define SERVO_MIN 500
#define SERVO_MAX 2500

// Front L298N: FL = B, FR = A
#define FL_IN1 2
#define FL_IN2 4
#define FL_EN 3
#define FR_IN1 7
#define FR_IN2 8
#define FR_EN 5

// Rear L298N: RL = A, RR = B
#define RL_IN1 10
#define RL_IN2 11
#define RL_EN 6
#define RR_IN1 A0
#define RR_IN2 A1
#define RR_EN 9

#define IR_FL A2
#define IR_FR A3
#define IR_RL 12
#define IR_RR 13
#define IR_ACTIVE_LOW true

enum Wheel { FL = 0, FR = 1, RL = 2, RR = 3 };
const int motorSpeed = 150;
int homeAngle[4] = {90, 90, 90, 100}; // provisional; calibrate
int liftAngle[4] = {0, 180, 180, 10}; // provisional; calibrate
const int servoChannel[4] = {0, 1, 2, 3};
const int sensorPin[4] = {IR_FL, IR_FR, IR_RL, IR_RR};

const unsigned long SERVO_MOVE_TIME = 1000UL;
const unsigned long HOLD_TIME = 2000UL;

enum State { IDLE, LIFTING, HOLDING, LOWERING, REAR_LOCKED };
State state = IDLE;
int activeWheel = -1, pendingWheel = -1;
unsigned long stateStartTime = 0;
bool inhibited[4] = {false, false, false, false};

void runMotor(int in1, int in2, int en) {
  digitalWrite(in1, HIGH);
  digitalWrite(in2, LOW);
  analogWrite(en, motorSpeed);
}
void runAllMotors() {
  runMotor(FL_IN1, FL_IN2, FL_EN);
  runMotor(FR_IN1, FR_IN2, FR_EN);
  runMotor(RL_IN1, RL_IN2, RL_EN);
  runMotor(RR_IN1, RR_IN2, RR_EN);
}
bool obstacleDetected(int wheel) {
  int v = digitalRead(sensorPin[wheel]);
  return IR_ACTIVE_LOW ? v == LOW : v == HIGH;
}
void updateInhibited() {
  for (int i=0; i<4; i++)
    if (inhibited[i] && !obstacleDetected(i)) inhibited[i] = false;
}
void moveServo(int wheel, int angle) {
  angle = constrain(angle, 0, 180);
  int pulseUs = map(angle, 0, 180, SERVO_MIN, SERVO_MAX);
  int ticks = (long)pulseUs * 4096L / 20000L;
  pwm.setPWM(servoChannel[wheel], 0, ticks);
}
void liftWheel(int wheel) {
  activeWheel = wheel;
  moveServo(wheel, liftAngle[wheel]);
  state = LIFTING;
  stateStartTime = millis();
  Serial.print(F("Lifting wheel index: ")); Serial.println(wheel);
}
void lowerWheel(int wheel) {
  moveServo(wheel, homeAngle[wheel]);
  state = LOWERING;
  stateStartTime = millis();
}
int findNextWheel(int excluded) {
  for (int i=0; i<4; i++)
    if (i != excluded && !inhibited[i] && obstacleDetected(i)) return i;
  return -1;
}
void updateRover() {
  updateInhibited();
  if (state == IDLE) {
    int n = findNextWheel(-1);
    if (n != -1) liftWheel(n);
  } else if (state == LIFTING) {
    if (pendingWheel == -1) pendingWheel = findNextWheel(activeWheel);
    if (millis()-stateStartTime >= SERVO_MOVE_TIME) {
      state = HOLDING; stateStartTime = millis();
      Serial.println(F("Lifted; 2-second hold started."));
    }
  } else if (state == HOLDING) {
    if (pendingWheel == -1) pendingWheel = findNextWheel(activeWheel);
    if (millis()-stateStartTime >= HOLD_TIME) {
      if (activeWheel == FL || activeWheel == FR) lowerWheel(activeWheel);
      else {
        Serial.println(F("Rear wheel remains lifted; sequence locked."));
        inhibited[activeWheel] = true;
        state = REAR_LOCKED;
      }
    }
  } else if (state == LOWERING) {
    if (millis()-stateStartTime >= SERVO_MOVE_TIME) {
      inhibited[activeWheel] = true;
      activeWheel = -1; state = IDLE;
      if (pendingWheel != -1 && !inhibited[pendingWheel] &&
          obstacleDetected(pendingWheel)) {
        int n = pendingWheel; pendingWheel = -1; liftWheel(n);
      } else pendingWheel = -1;
    }
  }
  // REAR_LOCKED: rear wheel remains lifted until manual return and reset.
}
void setup() {
  Serial.begin(9600);
  const int pins[] = {FL_IN1,FL_IN2,FL_EN,FR_IN1,FR_IN2,FR_EN,
                      RL_IN1,RL_IN2,RL_EN,RR_IN1,RR_IN2,RR_EN};
  for (unsigned int i=0; i<sizeof(pins)/sizeof(pins[0]); i++) pinMode(pins[i], OUTPUT);
  for (int i=0; i<4; i++) pinMode(sensorPin[i], INPUT);
  Wire.begin(); pwm.begin(); pwm.setPWMFreq(SERVO_FREQ); delay(500);
  for (int i=0; i<4; i++) moveServo(i, homeAngle[i]);
  delay(1500);
  runAllMotors();
  Serial.println(F("ROVER STARTED - all four motors commanded continuously"));
}
void loop() {
  runAllMotors(); // drive motors are never stopped by lift logic
  updateRover();
}
