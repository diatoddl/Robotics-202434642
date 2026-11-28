#include <Wire.h>

#define SDA_PIN 21
#define SCL_PIN 22
#define MPU_ADDR 0x68

#define LIDAR_RX 16

// Front Right
#define FR_IN1 26
#define FR_IN2 25

// Front Left
#define FL_IN1 19
#define FL_IN2 27

// Rear Right
#define RR_IN1 23
#define RR_IN2 12

// Rear Left
#define RL_IN1 0
#define RL_IN2 15

#define FRONT_THRESHOLD 250   // mm
#define TURN_ANGLE 30.0       // deg
#define YAW_TOLERANCE 3.0     // deg

enum State { MOVE, TURN };
State state = MOVE;

int motorPins[8] = {
    FR_IN1, FR_IN2,
    FL_IN1, FL_IN2,
    RR_IN1, RR_IN2,
    RL_IN1, RL_IN2
};

uint8_t packet[47];
uint16_t distances[360] = {0};

float yaw = 0.0;
float targetYaw = 0.0;
unsigned long lastTime = 0;


uint16_t readUInt16(uint8_t low, uint8_t high) {
    return low | (high << 8);
}

// 각도를 -180 ~ 180 범위로 맞춘다
float normalizeAngle(float angle) {
    while (angle > 180.0) angle -= 360.0;
    while (angle < -180.0) angle += 360.0;
    return angle;
}

// 왼쪽 바퀴 / 오른쪽 바퀴 (1: 정방향, -1: 역방향, 0: 정지)
void drive(int left, int right) {
    digitalWrite(FL_IN1, left > 0);
    digitalWrite(FL_IN2, left < 0);
    digitalWrite(RL_IN1, left > 0);
    digitalWrite(RL_IN2, left < 0);

    digitalWrite(FR_IN1, right > 0);
    digitalWrite(FR_IN2, right < 0);
    digitalWrite(RR_IN1, right > 0);
    digitalWrite(RR_IN2, right < 0);
}


void readLidar() {
    if (!Serial2.available()) {
        return;
    }

    if (Serial2.read() != 0x54) {
        return;
    }

    while (!Serial2.available()) {
    }

    if (Serial2.read() != 0x2C) {
        return;
    }

    for (int i = 2; i < 47; i++) {
        while (!Serial2.available()) {
        }

        packet[i] = Serial2.read();
    }

    float startAngle = readUInt16(packet[4], packet[5]) / 100.0;
    float endAngle = readUInt16(packet[42], packet[43]) / 100.0;

    if (endAngle < startAngle) {
        endAngle += 360.0;
    }

    float angleStep = (endAngle - startAngle) / 11.0;

    for (int i = 0; i < 12; i++) {
        int index = 6 + i * 3;
        uint16_t distance = readUInt16(packet[index], packet[index + 1]);

        int degree = (int)(startAngle + angleStep * i + 0.5) % 360;

        if (distance > 0) {
            distances[degree] = distance;
        }
    }
}


// 자이로 z축 각속도(deg/s)를 시간만큼 더해서 yaw를 구한다
void updateYaw() {
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x47);     // 자이로 Z축 데이터 레지스터
    Wire.endTransmission(false);
    Wire.requestFrom(MPU_ADDR, 2);

    if (Wire.available() < 2) {
        return;
    }

    int16_t gz_raw = (Wire.read() << 8) | Wire.read();
    float gz = gz_raw / 131.0;

    unsigned long now = millis();
    float dt = (now - lastTime) / 1000.0;
    lastTime = now;

    yaw = normalizeAngle(yaw + gz * dt);
}


void setup() {
    Serial.begin(115200);
    Serial2.begin(230400, SERIAL_8N1, LIDAR_RX, -1);

    for (int i = 0; i < 8; i++) {
        pinMode(motorPins[i], OUTPUT);
        digitalWrite(motorPins[i], LOW);
    }

    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.beginTransmission(MPU_ADDR);
    Wire.write(0x6B);
    Wire.write(0x00);
    Wire.endTransmission();

    lastTime = millis();
}

void loop() {
    readLidar();
    updateYaw();

    // 앞쪽 +-30° 중 가장 가까운 거리, 앞-왼쪽 / 앞-오른쪽 평균 거리
    uint16_t frontMin = 65535;
    float leftSum = 0, rightSum = 0;
    int leftCount = 0, rightCount = 0;

    for (int degree = 150; degree <= 210; degree++) {
        uint16_t d = distances[degree];
        if (d == 0) continue;

        if (d < frontMin) frontMin = d;

        if (degree < 180) {
            leftSum += d;
            leftCount++;
        } else {
            rightSum += d;
            rightCount++;
        }
    }

    float leftAvg = leftCount ? leftSum / leftCount : 0;
    float rightAvg = rightCount ? rightSum / rightCount : 0;

    if (state == MOVE) {
        if (frontMin >= FRONT_THRESHOLD) {
            drive(1, 1);
        } else {
            // 더 넓은 쪽으로 TURN_ANGLE만큼 회전
            drive(0, 0);
            targetYaw = normalizeAngle(yaw + (leftAvg > rightAvg ? TURN_ANGLE : -TURN_ANGLE));
            state = TURN;
        }
    } else {
        float error = normalizeAngle(targetYaw - yaw);

        if (fabs(error) < YAW_TOLERANCE) {
            drive(0, 0);
            state = MOVE;
        } else if (error > 0) {
            drive(-1, 1);   // 왼쪽 회전
        } else {
            drive(1, -1);   // 오른쪽 회전
        }
    }
}
