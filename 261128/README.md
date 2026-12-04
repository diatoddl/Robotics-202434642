# 2026.11.28 실습 — LiDAR 장애물 회피 (TurtleBot3)

**202434642 유주원**

## 실습 수행 과정
1. Gazebo에서 TurtleBot3 시뮬레이션을 실행하고, RViz2로 로봇 모델과 LiDAR 데이터를 확인
2. LiDAR로 앞쪽 거리를 보고, 막혀 있으면 왼쪽과 오른쪽 중 더 넓은 쪽으로 회전 (`simple_oa`)
3. odom에서 로봇이 바라보는 방향(yaw)을 받아 정해진 각도(30°)만큼만 회전하고 다시 전진 (`simple_yaw_oa`)
4. 과제: 구석에 갇혀 좌우로만 회전할 때, 후진해서 빠져나오기 (`simple_escape_oa`)

## 적용된 이론 및 기술
- **자율주행 흐름**: 인지(센서로 주변 파악) → 계획(어떻게 움직일지 결정) → 행동(속도, 방향 제어)
- **로봇 센서**
  - IMU: 회전, 가속도 측정. 오래 쓰면 오차가 쌓임
  - GNSS: 위성으로 절대 위치 측정. 실내에서는 신호가 막힘
  - Encoder: 바퀴 회전량으로 이동 거리 추정
  - LiDAR: 레이저로 360° 거리 측정. 빛이 닿지 않거나 굴절되는 곳은 측정이 어려움
- **LiDAR 데이터**: 측정 시작/끝 각도, 각도 간격, 거리 범위, 거리값 리스트로 구성
- **속도 명령 (`/cmd_vel`)**: 전진 속도(linear)와 회전 속도(angular)를 보내서 로봇을 움직임
- **odom과 yaw**: odom은 출발점부터 누적된 이동량. 여기서 로봇이 바라보는 방향(yaw)을 얻음
- **Euler와 Quaternion**
  - Euler(roll, pitch, yaw): 이해하기 쉽지만, 회전이 겹치면 축이 겹쳐 자유도를 잃을 수 있음
  - Quaternion(x, y, z, w): 이 문제가 없어서 로봇 방향 표현에 사용. 필요할 때 Euler로 바꿔 씀
- **구석 탈출**: 구석에서는 회전 각도를 키워도 좌우로만 돌다가 갇힘 → 후진해서 공간을 만든 뒤 크게 회전

## 구현 결과
- 앞이 비어 있으면 전진하고, 장애물을 만나면 넓은 쪽으로 회전하도록 구성함.
- yaw를 이용해 정해진 각도만큼 회전한 뒤 다시 전진하도록 구성함.
- 전진하지 못하고 회전만 반복하면 구석에 갇힌 것으로 보고, 후진 후 90° 회전해서 빠져나오도록 구성함.

## 제출 파일
- `3_lidar/`: LiDAR 장애물 회피 패키지
  - `simple_oa.py`: 넓은 쪽으로 회전하며 장애물 회피
  - `simple_yaw_oa.py`: 정해진 각도만큼 회전하며 장애물 회피
  - `simple_escape_oa.py`: 구석 탈출 추가 (과제)
- `1128 수업 필기.txt`: 수업 필기

## 실행 방법
패키지를 워크스페이스의 `src`에 넣고 빌드한 뒤, 시뮬레이션을 먼저 켜고 노드를 실행함.

```bash
cd ~/robot_navigation/colcon_ws
colcon build --packages-select 3_lidar
source install/setup.bash

ros2 launch turtlebot3_gazebo turtlebot3_dqn_stage1.launch.py   # 터미널 1: 시뮬레이션
ros2 run 3_lidar simple_escape_oa                               # 터미널 2: 회피 노드
```

## 필수 의존성
- ROS2, colcon, Python3
- TurtleBot3 시뮬레이션 (`turtlebot3_gazebo`), Gazebo, RViz2
- `tf_transformations` (Quaternion → Euler 변환)

## 참고 사항
- 로봇이 이상하게 움직이면 수업 가이드 0번 코드로 초기화
- RViz2에서 Fixed Frame, RobotModel, LaserScan 토픽을 설정해야 로봇과 LiDAR가 보인다.
