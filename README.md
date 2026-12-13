# Robotics

**202434642 유주원**

로보틱스 수업의 실습과 프로젝트 결과물을 정리합니다.<br>
각 실습 폴더는 수업 날짜(YYMMDD)로, 프로젝트 폴더는 Project00으로 설정합니다.<br>
폴더마다 기술 문서인 `README.md`가 작성되어 있습니다.

## 실습 목록

| 날짜 | 주제 | 주요 내용 |
| --- | --- | --- |
| [261114](./261114) | LED 점멸 | 로봇 기초, 아두이노 기초 (Tinkercad) |
| [261115](./261115) | 입력/PWM/서보 | 버튼/가변저항 입력, PWM으로 LED 밝기 조절, ESP32 서보 모터 제어 |
| [261121](./261121) | 센서/모터, ROS2 Pub/Sub | ESP32로 IMU(I²C)·LiDAR(UART)·모터 테스트, ROS2 talker/listener 노드 |
| [261122](./261122) | ROS2 Launch/Service | 키 입력 좌표 변환 노드, launch 파일, 커스텀 msg/srv, 서비스 서버/클라이언트 |
| [261128](./261128) | LiDAR 장애물 회피 (ROS2) | LiDAR 기반 장애물 회피 노드, yaw 회전 제어, 구석 탈출(후진) |
| [261129](./261129) | TF, LiDAR 점 지도 | 정적/동적 TF 브로드캐스트, TF 리스너 좌표 변환, LiDAR 점을 RViz에 표시 |
| [261205](./261205) | SLAM, 커스텀 월드 | SLAM 지도 작성·저장, 커스텀 월드, EKF 센서 퓨전, 설정 파일을 내 패키지로 관리 |
| [261206](./261206) | Nav2, Costmap, BT | Nav2 자율주행, costmap 설정, 경로 계획 알고리즘, Behavior Tree |
| [261212](./261212) | Behavior Tree, micro-ROS | Groot2로 BT 수정(`11_bt`), micro-ROS Agent 빌드, ESP32와 ROS2 연결 |

## 프로젝트 목록

| 프로젝트 | 주제 | 주요 내용 |
| --- | --- | --- |
| [Project01](./Project01) | 장애물 회피 주행 | ESP32 보드 + LiDAR로 장애물을 피해 주행, 수도 코드, 시연 영상 |
| [Project02](./Project02) | Behavior Tree 실패 복구 | Nav2 BT를 Groot2로 수정해 실패 원인(위치 오류 / 장애물)별로 복구 행동 선택 후 재계획 |
| [FinalProject](./FinalProject) | Gazebo에서 실제 로봇까지 | 탈출 FSM 매핑, narrow_world Costmap·MPPI 튜닝, BT 복구, ESP32 micro-ROS 펌웨어로 실제 로봇 매핑 |

## 사용 환경

- Tinkercad Circuits
- Arduino IDE + ESP32 보드
- Ubuntu 24.04, ROS2 Jazzy + colcon (Python, `rclpy`)
- TurtleBot3 시뮬레이션 (Gazebo Harmonic, RViz2)
- SLAM Toolbox, Nav2 (MPPI 컨트롤러), Groot2
- ESP-IDF v5.5, micro-ROS (WiFi UDP)
