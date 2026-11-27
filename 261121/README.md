# 2026.11.21 실습 — ESP32 센서/모터 테스트, ROS2 Pub/Sub
 
**202434642 유주원**
 
## 실습 수행 과정
1. ESP32로 IMU(MPU6050) 값 읽기: I²C 통신으로 가속도·각속도를 읽어 시리얼에 출력
2. ESP32로 LiDAR 거리 읽기: UART로 패킷을 받아 0°~359° 각도별 거리를 저장하고 한 바퀴마다 출력
3. 모터 4개(FR, FL, RR, RL)를 하나씩 정방향 → 정지 → 역방향으로 돌리는 테스트
4. ROS2 패키지 `1_pubsub`를 만들고 talker(발행) / listener(구독) 노드 작성
(자세한 필기 내용은 **1121_수업필기.md** 파일 참조)
 
## 적용된 이론 및 기술
- I²C: SDA 21번, SCL 22번 핀, MPU6050 주소 `0x68`
  - `0x6B`(PWR_MGMT_1)에 `0x00`을 써서 sleep 해제
  - 읽은 숫자를 보기 쉬운 단위(가속도 m/s², 회전 속도 deg/s)로 바꿔서 출력
- LiDAR는 UART 통신으로 연결 (LiDAR가 보내기만 해서 받는 선 RX만 사용)
- 모터는 핀 2개(IN1, IN2) 중 어느 쪽을 HIGH로 주느냐에 따라 회전 방향이 바뀜
- ROS2 Node, Topic(`/demo_topic`), Publisher / Subscriber, `std_msgs/String`

## 구현 결과
- 시리얼 모니터에 `Accel [m/s^2]` / `Gyro [deg/s]` 값이 0.1초마다 출력됨.
- LiDAR가 한 바퀴 돌 때마다 `각도 deg : 거리 mm`가 0°~359°까지 출력됨.
- 모터가 FR → FL → RR → RL 순서로 1초 정방향, 1초 역방향 회전함.
- talker가 `Hello ROS2: 경과초`를 1초마다 발행하고, listener가 `Received: ...`로 출력함.

## 제출 파일
- `imu_test.ino`: MPU6050 가속도/자이로 읽기
- `lidar_test.ino`: LiDAR 거리 데이터 읽기
- `motor_test.ino`: 모터 4개 정/역방향 테스트
- `1_pubsub/`: ROS2 Pub/Sub 패키지 (`talker.py`, `listener.py`, `setup.py`, `package.xml`)
- `1121_수업필기.md`: 수업 필기

## 실행 방법
- **ESP32 (.ino)**: Arduino IDE에서 파일을 열고 ESP32 보드로 업로드함. 시리얼 모니터를 115200으로 맞춤.
- **ROS2 (1_pubsub)**: 패키지를 `colcon_ws/src`에 넣고 워크스페이스에서 빌드함. 터미널 2개에서 각각 실행함.
```bash
cd ~/robot_navigation/colcon_ws
colcon build packages 1_pubsub
source install/setup.bash
 
ros2 run 1_pubsub talker     # 터미널 1
ros2 run 1_pubsub listener   # 터미널 2
```
 
## 필수 의존성
- Arduino IDE, `esp32` 보드 패키지 (`Wire`는 기본 내장)
- 부품: ESP32, MPU6050(IMU), LiDAR, 모터
- ROS2, colcon, Python3
 
## 참고 사항
 
**imu_test**
- MPU6050은 전원이 들어오면 sleep 상태라서 `0x6B`에 `0x00`을 써서 먼저 깨워야 한다!
- `endTransmission(false)`: 통신을 끊지 않고 바로 이어서 읽기

**lidar_test**
- UART는 TX ↔ RX를 엇갈려 연결한다! LiDAR는 보내기만 하니까 ESP32의 TX는 `-1`(사용 안 함)
- 각도 기준: 뒤 0°, 왼쪽 90°, 앞 180°, 오른쪽 270°
- 거리 0은 유효하지 않은 값이라 저장하지 않는다.

**motor_test**
- IN1 HIGH / IN2 LOW = 정방향, IN1 LOW / IN2 HIGH = 역방향, 둘 다 LOW = 정지

**1_pubsub**
- 빌드는 워크스페이스에서, 패키지 생성은 `src`에서!!!
- 새 노드는 `setup.py`의 `entry_points`에 등록해야 `ros2 run`으로 실행된다!!!
- talker와 listener의 토픽 이름(`/demo_topic`)과 메시지 타입이 같아야 통신된다.
 
