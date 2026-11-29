# Robotics

**202434642 유주원**

로보틱스 수업의 실습과 프로젝트 결과물을 정리합니다.<br>
각 실습 폴더는 수업 날짜(YYMMDD)로, 프로젝트 폴더는 Project00으로 설정합니다.<br>
폴더마다 기술 문서인 `README.md`가 작성되어 있습니다.

## 실 목록

| 날짜 | 주제 | 주요 내용 |
| --- | --- | --- |
| [261114](./261114) | LED 점멸 | 로봇 기초, 아두이노 기초 (Tinkercad) |
| [261115](./261115) | 입력/PWM/서보 | 버튼/가변저항 입력, PWM으로 LED 밝기 조절, ESP32 서보 모터 제어 |
| [261121](./261121) | 센서/모터, ROS2 Pub/Sub | ESP32로 IMU(I²C)·LiDAR(UART)·모터 테스트, ROS2 talker/listener 노드 |
| [261122](./261122) | ROS2 Launch/Service | 키 입력 좌표 변환 노드, launch 파일, 커스텀 msg/srv, 서비스 서버/클라이언트 |
| [261128](./261128) | LiDAR 장애물 회피 (ROS2) | LiDAR 기반 장애물 회피 노드, yaw 회전 제어, 구석 탈출(후진) |
 
## 프로젝트 목록
 
| 프로젝트 | 주제 | 주요 내용 |
| --- | --- | --- |
| [Project01](./Project01) | 장애물 회피 주행 | ESP32 보드 + LiDAR로 장애물을 피해 주행, 수도 코드, 시연 영상 |
 

## 폴더 구성

```
Robotics-202434642/
├── README.md (현재 파일)
├── 261114/
│   ├── README.md
│   ├── 1114_수업필기.txt
│   └── tinkercadLedTest.txt / .png
├── 261115/
│   ├── README.md
│   ├── 1115_수업필기.txt
│   ├── 1~4_*.txt / .png   # 버튼/가변저항/LED 실습 코드, 회로 캡처 (Tinkercad)
│   └── 5-1~5-3_Servo*     # ESP32 서보 모터 실습 코드
├── 261121/
│   ├── README.md
│   ├── 1121_수업필기.md
│   ├── imu_test.ino / lidar_test.ino / motor_test.ino   # ESP32 센서/모터 테스트
│   └── 1_pubsub/          # ROS2 Pub/Sub 패키지 (talker, listener)
├── 261122/
│   ├── README.md
│   ├── 1_pubsub/          # talker_key, processor, launch 파일 추가
│   ├── custom_interfaces/ # 커스텀 msg/srv (Num, RobotPose, AddTwoInts, MoveRobot)
│   └── 2_srvmsg/          # 서비스 서버/클라이언트 (add_ints, move_robot)
├── 261128/
│   ├── 1128 수업 필기.txt
│   └── 3_lidar/           # LiDAR 장애물 회피 노드 (simple_oa, simple_yaw_oa, simple_escape_oa)
└── Project01/
    ├── README.md
    ├── obstacle_avoidance.ino   # 장애물 회피 주행 코드 (ESP32)
    ├── pseudocode.png           # 수도 코드
    └── project01.mp4            # 시연 영상
```
 
## 사용 환경

- Tinkercad Circuits
- Arduino IDE + ESP32 보드
- ROS2 + colcon (Python, `rclpy`)
