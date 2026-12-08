/* RobotMotorsControl — управление моторами робота (ESP32-S3 + L298N)
    Версия 2: плавный разгон/торможение, неблокирующий цикл, скорость как параметр команды ("forward 200")
*/ 

// Назначение пинов платы
const int IN1 = 4;    // левый мотор, направление А
const int IN2 = 5;    // левый мотор, направление B
const int IN3 = 7;    // правый мотор, направление A
const int IN4 = 15;   // правый мотор, направление B
const int ENA = 6;    // левый мотор, ШИМ (скорость)
const int ENB = 16;   // правый мотор, ШИМ (скорость)

// Определение переменных для платы, касаемо моторов (скорость, время, изменение шага)
const int  MOVE_TIME         = 2000;  // длительность движения, мс
const int  DEFAULT_SPEED     = 160;   // скорость по умолчанию (0..255)
const int  RAMP_STEP         = 5;     // шаг изменения скорости за один тик разгона
const unsigned long RAMP_STEP_MS = 20;      // период тика разгона, мс
const unsigned long SERIAL_TIMEOUT_MS = 3000; // автостоп при молчании порта, мс

// Определение состояния моторов
int targetLeft = 0, targetRight = 0;   // куда должны прийти скорости
int currentLeft = 0, currentRight = 0; // текущая скорость (плавно догоняет target)
unsigned long moveStart = 0;           // момент старта движения
bool moving = false;
unsigned long lastCommandTime = 0;     // момент последней команды по Serial

// Определение направления

void setPins(int leftDir, int rightDir) {
  digitalWrite(IN1, (leftDir  < 0) ? HIGH : LOW);
  digitalWrite(IN2, (leftDir  > 0) ? HIGH : LOW);
  digitalWrite(IN3, (rightDir < 0) ? HIGH : LOW);
  digitalWrite(IN4, (rightDir > 0) ? HIGH : LOW);
}

// Функция для скорости мотора

void setMotors(int left, int right) {
  targetLeft = left;
  targetRight = right;
  if (left != 0 || right != 0) {
    moving = true;
    moveStart = millis();
  }
}

// Функция для остановки мотора
void stopMotors() {
  targetLeft = 0;
  targetRight = 0;
  moving = false;
  setPins(0, 0);
}

// Функция для определения скорости и направления движения мотора (вперед назад и тд и с какой скоростью)

void handleCommand(String cmd) {
  cmd.trim();
  cmd.toLowerCase();

  int speed = DEFAULT_SPEED;
  int sp = cmd.indexOf(' ');
  if (sp > 0) {                                    // есть параметр: "forward 200"
    speed = cmd.substring(sp + 1).toInt();
    if (speed < 0 || speed > 255) speed = DEFAULT_SPEED;  // защита от мусора
    cmd = cmd.substring(0, sp);
  }

  if      (cmd == "forward") { setPins(0, 1);   setMotors(speed, speed); }
  else if (cmd == "back")    { setPins(-1, -1); setMotors(speed, speed); }
  else if (cmd == "left")    { setPins(-1, 1);  setMotors(speed, speed); }
  else if (cmd == "right")   { setPins(1, -1);  setMotors(speed, speed); }
  else if (cmd == "stop")    stopMotors();
  else                       Serial.println("Unknown command");

  lastCommandTime = millis();
}

// Инициализируем весь процесс (от запуска до отклика моторов) + промежуточные движения.
void setup() {
  Serial.begin(115200);

  pinMode(IN1, OUTPUT);
  pinMode(IN2, OUTPUT);
  pinMode(IN3, OUTPUT);
  pinMode(IN4, OUTPUT);
  pinMode(ENA, OUTPUT);
  pinMode(ENB, OUTPUT);

  stopMotors();
  analogWrite(ENA, 0);
  analogWrite(ENB, 0);

  Serial.println("RobotMotorsControl v2 ready");
  Serial.println("Commands: forward/back/left/right/stop [speed 0-255]");
}

// loop - вызов всех функции и ожидание отклика (поступление переменных в функции)
void loop() {
  unsigned long now = millis();

  // 1. Получение команд
  if (Serial.available()) {
    String cmd = Serial.readStringUntil('\n');
    handleCommand(cmd);
  }

  // 2. Автостоп по таймеру движения
  if (moving && now - moveStart >= MOVE_TIME) stopMotors();

  // 3. Аварийный автостоп: если порт молчит дольше лимита, а моторам задана ненулевая цель — останавливаемся
  if (now - lastCommandTime > SERIAL_TIMEOUT_MS && (targetLeft || targetRight)) {
    stopMotors();
  }

  // 4. Плавный разгон/торможение: current догоняет target с шагом RAMP_STEP каждые RAMP_STEP_MS
  static unsigned long lastRamp = 0;
  if (now - lastRamp >= RAMP_STEP_MS) {
    lastRamp = now;

    if (currentLeft < targetLeft)
      currentLeft += min(RAMP_STEP, targetLeft - currentLeft);
    else if (currentLeft > targetLeft)
      currentLeft -= min(RAMP_STEP, currentLeft - targetLeft);

    if (currentRight < targetRight)
      currentRight += min(RAMP_STEP, targetRight - currentRight);
    else if (currentRight > targetRight)
      currentRight -= min(RAMP_STEP, currentRight - targetRight);

    analogWrite(ENA, currentLeft);
    analogWrite(ENB, currentRight);
  }
}
