#include <WiFi.h>
#include <HTTPClient.h>

const char* ssid = "J.I.R";
const char* password = "12348765";
const char* serverUrl = "http://192.168.229.214:3000";  // Local server

// === Pin Definitions ===
#define IN1 27
#define IN2 26
#define IN3 25
#define IN4 33
#define ENA 14
#define ENB 32

#define IR_LEFT 19
#define IR_CENTER 18
#define IR_RIGHT 4

#define TRIG_PIN 22
#define ECHO_PIN 21
#define BUZZER_PIN 23

// === Global Variables ===
int motorSpeed = 110;
String instruction = "";
int instructionIndex = 0;
bool inTransit = false;
bool waitingCommand = true;
bool obstacleDetected = false;
unsigned long lastCommandTime = 0;

WiFiClient client;
String currentCommand = "";
String robotStatus = "IDLE";  // idle, in-transit, returning

void setup() {
  Serial.begin(115200);
  WiFi.begin(ssid, password);
  // Serial.print("Connecting to WiFi...");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    // Serial.print(".");
  }
  // Serial.println("\nConnected!");

  pinMode(IR_LEFT, INPUT);
  pinMode(IR_CENTER, INPUT);
  pinMode(IR_RIGHT, INPUT);

  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);

  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  digitalWrite(BUZZER_PIN, LOW);

  stopMotors();
}

void loop() {
  if (WiFi.status() == WL_CONNECTED) {
    // Get new command from server
    if (robotStatus == "IDLE") {
      getCommand();
      delay(3000);
    }
  }

  if (inTransit) {
    long distance = getDistance();
    if (distance < 20) {
      if (!obstacleDetected) {
        obstacleDetected = true;
        stopMotors();
        buzz(200, 2);
      }
      return;
    } else {
      obstacleDetected = false;
    }

    int left = digitalRead(IR_LEFT);
    int center = digitalRead(IR_CENTER);
    int right = digitalRead(IR_RIGHT);

    if (left == HIGH && center == HIGH && right == HIGH) {
      if (instructionIndex < instruction.length()) {
        char cmd = instruction.charAt(instructionIndex++);
        stopMotors();
        delay(100);

        if (cmd == 'L') turnLeftUntilLine();
        else if (cmd == 'R') turnRightUntilLine();
        else if (cmd == 'U') uTurnUntilLine();
        else if (cmd == 'F') {
          moveForward(motorSpeed);
          delay(200);
        } else if (cmd == 'C') {
          stopMotors();
          buzz(400, 3);
          Serial.println("RETURNING");
          robotStatus = "RETURNING";
          updateStatus();
          delay(5000);
        } else if (cmd == 'D') {
          stopMotors();
          buzz(400, 1);
          Serial.println("DONE");
          robotStatus = "IDLE";
          updateStatus();
          inTransit = false;
          waitingCommand = true;
        }
        delay(300);
      } else {
        stopMotors();
        inTransit = false;
        waitingCommand = true;
      }
    } else {
      followLine(left, center, right);
    }
  }

  delay(50);
}

// === Get Command ===
void getCommand() {
  HTTPClient http;
  String fullUrl = String(serverUrl) + "/getCommand";
  http.begin(client, String(serverUrl) + "/getCommand");
  int httpCode = http.GET();

  if (httpCode == HTTP_CODE_OK) {
    String payload = http.getString();
    payload.trim();
    if (payload.length() > 0) {
      currentCommand = payload;
      instruction = currentCommand;
      Serial.println(currentCommand);  // Send to Arduino
      robotStatus = "In-Transit";
      if (instruction.length() > 0 && instruction.indexOf("D") != -1) {
        updateStatus();
        inTransit = true;
        instructionIndex = 0;
        waitingCommand = false;
      }
    }
  }
  http.end();
}

// === Update Status ===
void updateStatus() {
  HTTPClient statusHttp;
  statusHttp.begin(client, String(serverUrl) + "/updateStatus?status=" + robotStatus);
  statusHttp.GET();
  statusHttp.end();
}

// === Movement Functions ===
void stopMotors() {
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
}

void moveForward(int speed) {
  analogWrite(ENA, speed);
  analogWrite(ENB, speed);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
}

void turnLeftUntilLine() {
  moveForward(motorSpeed);
  delay(300);
  analogWrite(ENA, 90);
  analogWrite(ENB, 130);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  delay(300);
  while (digitalRead(IR_CENTER) == LOW)
    ;
  stopMotors();
  delay(100);
}

void turnRightUntilLine() {
  moveForward(motorSpeed);
  delay(300);
  analogWrite(ENA, 130);
  analogWrite(ENB, 90);
  digitalWrite(IN1, HIGH);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);
  delay(300);
  while (digitalRead(IR_CENTER) == LOW)
    ;
  stopMotors();
  delay(100);
}

void uTurnUntilLine() {
  moveForward(motorSpeed);
  delay(300);
  analogWrite(ENA, 140);
  analogWrite(ENB, 140);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, HIGH);
  digitalWrite(IN4, LOW);
  while (digitalRead(IR_CENTER) == LOW)
    ;
  stopMotors();
  delay(100);
}

void reverseUntilLine() {
  analogWrite(ENA, motorSpeed);
  analogWrite(ENB, motorSpeed);
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, HIGH);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, HIGH);

  unsigned long startTime = millis();
  while ((digitalRead(IR_LEFT) == LOW && digitalRead(IR_CENTER) == LOW && digitalRead(IR_RIGHT) == LOW) && millis() - startTime < 3000) {
    // Keep reversing until any sensor sees black line or timeout
  }
  stopMotors();
  delay(100);
}

// === Line Following Logic ===
void followLine(int left, int center, int right) {
  if (left == LOW && center == HIGH && right == LOW) {
    moveForward(motorSpeed);
  } else if (left == HIGH && right == LOW) {
    analogWrite(ENA, 90);
    analogWrite(ENB, 130);
    digitalWrite(IN1, LOW);
    digitalWrite(IN2, HIGH);
    digitalWrite(IN3, HIGH);
    digitalWrite(IN4, LOW);
  } else if (right == HIGH && left == LOW) {
    analogWrite(ENA, 130);
    analogWrite(ENB, 90);
    digitalWrite(IN1, HIGH);
    digitalWrite(IN2, LOW);
    digitalWrite(IN3, LOW);
    digitalWrite(IN4, HIGH);
  } else if (left == HIGH && center == HIGH && right == HIGH) {
    stopMotors();
  } else if (left == LOW && center == LOW && right == LOW) {
    reverseUntilLine();
  } else {
    stopMotors();
  }
}

// === Obstacle Distance ===
long getDistance() {
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);
  long duration = pulseIn(ECHO_PIN, HIGH);
  return duration * 0.034 / 2;
}

// === Buzzer ===
void buzz(int duration, int count) {
  for (int i = 0; i < count; i++) {
    digitalWrite(BUZZER_PIN, HIGH);
    delay(duration);
    digitalWrite(BUZZER_PIN, LOW);
    delay(100);
  }
}