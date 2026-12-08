/*
 * Управление двигателями робота: ESP32-S3 + драйвер L298N.
 *
 * Подключение:
 *   IN1 -> GPIO 4    IN2 -> GPIO 5    ENA -> GPIO 6  (левый мотор)
 *   IN3 -> GPIO 7    IN4 -> GPIO 15   ENB -> GPIO 16 (правый мотор)
 *   Питание моторов: 5–12 В на L298N, общая земля с ESP32-S3.
 *
 * Команды в Serial Monitor (115200): forward / back / left / right / stop
 */

#include <Arduino.h>

const int IN1 = 4, IN2 = 5, ENA = 6;    // левый мотор
const int IN3 = 7, IN4 = 15, ENB = 16;  // правый мотор

const int SPEED = 160;                  // скорость ШИМ, 0..255
const unsigned long MOVE_TIME = 2000;   // длительность движения, мс

// Без аргументов по умолчанию — иначе препроцессор .ino сломает сборку
void setMotors(int left, int right, bool revLeft, bool revRight) {
  digitalWrite(IN1, revLeft);
  digitalWrite(IN2, !revLeft);
  digitalWrite(IN3, revRight);
  digitalWrite(IN4, !revRight);
  analogWrite(ENA, left);
  analogWrite(ENB, right);
}

void forward()    { setMotors(SPEED, SPEED, false, false); }
void back()       { setMotors(SPEED, SPEED, true,  true);  }
void turnLeft()   { setMotors(SPEED, SPEED, true,  false); }
void turnRight()  { setMotors(SPEED, SPEED, false, true);  }

void stopMotors() {
  digitalWrite(IN1, LOW);
  digitalWrite(IN2, LOW);
  digitalWrite(IN3, LOW);
  digitalWrite(IN4, LOW);
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);
}

void runFor(unsigned long ms) {
  delay(ms);
  stopMotors();
  Serial.println("Остановлен");
}

void setup() {
  Serial.begin(115200);
  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);
  stopMotors();
  Serial.println("Готов. Команды: forward / back / left / right / stop");
}

void loop() {
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    cmd.trim();
    cmd.toLowerCase();

    if (cmd == "forward")    { Serial.println("Вперёд");  forward();   runFor(MOVE_TIME); }
    else if (cmd == "back")  { Serial.println("Назад");   back();      runFor(MOVE_TIME); }
    else if (cmd == "left")  { Serial.println("Влево");   turnLeft();  runFor(MOVE_TIME); }
    else if (cmd == "right") { Serial.println("Вправо");  turnRight(); runFor(MOVE_TIME); }
    else if (cmd == "stop")  { Serial.println("Стоп");    stopMotors(); }
    else if (cmd.length() > 0) { Serial.println("Неизвестная команда"); }
  }
}
