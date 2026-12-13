# Final Project — Gazebo에서 실제 로봇까지

**202434642 유주원**

앞의 두 프로젝트(Project #1 장애물 회피, Project #2 Behavior Tree)를 합쳐 Gazebo에서 자율주행 시스템을 만들고,
그것을 실제 로봇 하드웨어(ESP32 + LiDAR + 엔코더 4개 + IMU)에 옮긴 프로젝트입니다.

프로젝트의 목표를 아래와 같이 생각하며 만들었습니다.
> **Gazebo가 대신 만들어 주던 데이터(TF, Odometry, LaserScan, 시간)를 실제 로봇에서는 무엇이 만드는가?**

- 발표 자료: [`docs/최종 프로젝트 발표.pdf`](./docs/최종%20프로젝트%20발표.pdf)
- 시연 영상: [`docs/videos/`](./docs/videos)

<br>

## 목차

0. [결과 요약](#0-결과-요약)
1. [폴더 구조](#1-폴더-구조)
2. [환경 설치](#2-환경-설치)
3. [Part 1. Project #1 저수준 장애물 회피](#3-part-1-project-1-저수준-장애물-회피)
4. [Part 2. 3_lidar 탈출 FSM](#4-part-2-3_lidar-탈출-fsm)
5. [Part 3. narrow_world 자율주행 (Costmap, MPPI 튜닝)](#5-part-3-narrow_world-자율주행-costmap-mppi-튜닝)
6. [Part 4. Behavior Tree 실패 복구](#6-part-4-behavior-tree-실패-복구)
7. [Part 5. 실제 로봇 하드웨어 자율주행](#7-part-5-실제-로봇-하드웨어-자율주행)
8. [제출 파일](#8-제출-파일)
9. [문제 해결](#9-문제-해결)
10. [한계와 개선 방향](#10-한계와-개선-방향)

<br>

## 0. 결과 요약

| Part | 내용 | 환경 | 결과 | 영상 |
| --- | --- | --- | --- | --- |
| 1 | LiDAR만으로 장애물 회피 (ESP32 단독) | 실제 로봇 | 성공 | [1.project01.mp4](./docs/videos/1.project01.mp4) |
| 2 | 탈출 FSM으로 회피 주행하며 SLAM 매핑 | Gazebo `custom_world` | 성공 | [2.lidar_escape.mp4](./docs/videos/2.lidar_escape.mp4) |
| 3 | Nav2로 네 방(동·서·남·북) 자율주행 | Gazebo `narrow_world` | 성공 | [3.narrow_world.mp4](./docs/videos/3.narrow_world.mp4) |
| 4 | 실패 원인별 복구 Behavior Tree | Gazebo `custom_world` | 성공 | [4.Project02_bt.mp4](./docs/videos/4.Project02_bt.mp4) |
| 5 | 실제 로봇으로 매핑 + 자율주행 | 실제 로봇 | **매핑 성공, 자율주행 실패** | [5.로봇 매핑 영상.mp4](./docs/videos/5.로봇%20매핑%20영상.mp4) |

<br>

## 1. 폴더 구조

```
FinalProject/
├── README.md
├── docs/
│   ├── 최종 프로젝트 발표.pdf
│   ├── narrow_world_tuning.txt         # Part 3 튜닝 기록 (원본 메모)
│   ├── hardware_navigation_guide.txt   # Part 5 하드웨어 실행 메모 (원본 메모)
│   ├── images/                         # FSM 다이어그램, BT 스크린샷, 실제 맵
│   └── videos/                         # 시연 영상 1~5
└── robot_navigation/                   # → ~/robot_navigation 으로 복사해서 사용
    ├── colcon_ws/
    │   ├── src/
    │   │   ├── 3_lidar/                # Part 2: 탈출 FSM 노드 (simple_escape.py)
    │   │   ├── 6_gazebo/               # custom_world 월드
    │   │   ├── 8_custom_config/        # Part 2: custom_world + SLAM 실행 launch
    │   │   ├── 9_navigation/           # Part 3, 4: Gazebo 월드 launch (custom / narrow)
    │   │   ├── 10_costmap/             # costmap 실습 패키지
    │   │   ├── 11_bt/                  # Part 3, 4: 튜닝한 Nav2 파라미터 + 수정한 BT
    │   │   ├── final_project/          # Part 5: 실제 로봇용 TF 노드, URDF, Nav2 설정, launch
    │   │   └── (1_pubsub ~ 7_sensor_fusion, custom_interfaces: 이전 실습 패키지)
    │   ├── behavior_trees/nav_to.xml   # Part 5에서 쓰는 BT (11_bt의 nav_to.xml과 같음)
    │   ├── map/                        # custom_world, narrow_map, final_map
    │   └── rviz/final_config.rviz
    ├── firmware/esp32/                 # Part 5: ESP-IDF 펌웨어 (main.cpp)
    └── scripts/idfsh                   # ESP-IDF 환경 활성화 스크립트
```

<br>

## 2. 환경 설치

### 2-1. 공통 환경

- Ubuntu 24.04, ROS2 Jazzy, Gazebo Harmonic
- ROS2 패키지

```bash
sudo apt update
sudo apt install ros-jazzy-desktop ros-dev-tools \
                 ros-jazzy-tf2-ros ros-jazzy-tf-transformations \
                 ros-jazzy-rmw-cyclonedds-cpp \
                 ros-jazzy-turtlebot3-gazebo ros-jazzy-turtlebot3-description ros-jazzy-turtlebot3-teleop \
                 ros-jazzy-ros-gz ros-jazzy-ros-gz-sim ros-jazzy-ros-gz-bridge \
                 ros-jazzy-rviz2 ros-jazzy-slam-toolbox \
                 ros-jazzy-navigation2 ros-jazzy-nav2-bringup ros-jazzy-nav2-map-server \
                 ros-jazzy-teleop-twist-keyboard
```

- 환경 변수 (`~/.bashrc`)

```bash
echo "source /opt/ros/jazzy/setup.bash" >> ~/.bashrc
echo "export RMW_IMPLEMENTATION=rmw_cyclonedds_cpp" >> ~/.bashrc
echo "export ROS_DOMAIN_ID=0" >> ~/.bashrc      # 같은 네트워크의 다른 사람과 겹치지 않는 번호
source ~/.bashrc
```

### 2-2. 작업 공간 준비와 빌드

launch 파일과 맵 경로가 `~/robot_navigation/colcon_ws`를 기준으로 되어 있으므로, 반드시 이 위치에 둡니다.

```bash
git clone https://github.com/diatoddl/Robotics-202434642.git
cp -r Robotics-202434642/FinalProject/robot_navigation ~/robot_navigation

cd ~/robot_navigation/colcon_ws
colcon build
source install/setup.bash
echo "source ~/robot_navigation/colcon_ws/install/setup.bash" >> ~/.bashrc
```

> 패키지 이름이 숫자로 시작해서 빌드·실행할 때 `does not follow the naming conventions` 경고가 나오지만 동작에는 문제가 없습니다.

Part 5(실제 로봇)는 ESP-IDF와 micro-ROS Agent가 추가로 필요합니다. [7-6. 실행 방법](#7-6-실행-방법)에 정리했습니다.

<br>

## 3. Part 1. Project #1 저수준 장애물 회피

ESP32 보드 하나에서 LiDAR 데이터를 직접 읽어 장애물을 피하는 저수준 주행입니다. 자세한 내용은 [Project01](../Project01)에 있습니다.

### 알고리즘

| 상태 | 조건 | 동작 |
| --- | --- | --- |
| MOVE | 정면(LiDAR 180°) 최소 거리 > 250 mm | 직진 (PWM 150) |
| MOVE → TURN | 정면이 막힘 | 좌·우 중 더 넓은 쪽으로 30° 제자리 회전 (PWM 180) |
| 탈출 | 회전 방향이 좌 → 우 → 좌처럼 계속 바뀜 | 한쪽으로 90° 크게 회전 |
| TURN → MOVE | 회전 시간 경과 | 정지 → 새로 한 바퀴 스캔 → MOVE |

- LiDAR 좌표: 0° = 뒤, 90° = 왼쪽, 180° = 정면, 270° = 오른쪽
- 한 바퀴 스캔이 끝날 때마다 판단합니다.

### 한계

회전량을 **시간으로만 추정**했습니다(90°/s 가정). 바닥 마찰과 배터리 전압에 따라 실제 각도가 달라져,
Part 2에서 오도메트리 기반 폐루프 회전으로 개선했습니다.

<br>

## 4. Part 2. 3_lidar 탈출 FSM

### 4-1. 개요

Project #1의 회피 알고리즘을 ROS2 노드(`3_lidar/simple_escape.py`)로 옮기고,
이 노드로 Gazebo `custom_world`를 돌아다니며 SLAM으로 지도를 만듭니다.

| 토픽 | 방향 | 타입 | 용도 |
| --- | --- | --- | --- |
| `/scan` | 구독 | `sensor_msgs/LaserScan` | 정면, 좌·우 거리 |
| `/odom` | 구독 | `nav_msgs/Odometry` | 현재 yaw (회전 폐루프) |
| `/cmd_vel` | 발행 | `geometry_msgs/TwistStamped` | 속도 명령 |

### 4-2. FSM 다이어그램

![탈출 FSM](./docs/images/2.fsm.png)

### 4-3. 상태와 전이

| 현재 상태 | 조건 | 다음 상태 | 동작 |
| --- | --- | --- | --- |
| MOVE | `front_min > 0.25 m` | MOVE | 0.2 m/s 직진, `changed = 0`, `pre_angle = 0` |
| MOVE | `front_min ≤ 0.25 m`, `changed < 2` | TURN | 넓은 쪽으로 **30°~90° 무작위** 목표 yaw 설정 |
| MOVE | `front_min ≤ 0.25 m`, `changed ≥ 2` | TURN | **직전 방향으로 90°** 목표 yaw 설정 (탈출), `changed = 0` |
| TURN | `|target_yaw − current_yaw| > 0.05 rad` | TURN | 0.5 rad/s 제자리 회전 |
| TURN | `|target_yaw − current_yaw| ≤ 0.05 rad` | MOVE | 회전 종료 |

### 4-4. 코드 리뷰

**① 인지: 정면 ±30° 부채꼴**

```python
left_vals  = [d for d in scan.ranges[:31]  if math.isfinite(d)]   # 0° ~ +30° (왼쪽 앞)
right_vals = [d for d in scan.ranges[-30:] if math.isfinite(d)]   # -30° ~ 0° (오른쪽 앞)
front_min  = min(left_vals + right_vals)
```

- ROS LaserScan은 정면이 0°, 반시계가 +이므로 배열 앞 31개가 왼쪽 앞, 뒤 30개가 오른쪽 앞입니다.
- `inf`(측정 범위 밖) 값은 평균 계산에서 뺍니다.
- 좌·우 평균 거리(`left_avg`, `right_avg`)를 비교해 더 넓은 쪽으로 돕니다.

**② 회전: 오도메트리 yaw 폐루프**

```python
_, _, self.current_yaw = euler_from_quaternion([q.x, q.y, q.z, q.w])   # /odom 콜백
angle_diff = self.normalize_angle(self.target_yaw - self.current_yaw)  # -π ~ π로 정규화
if abs(angle_diff) > self.yaw_tolerance:   # 0.05 rad
    ts.twist.angular.z = self.angular_speed * (1 if angle_diff > 0 else -1)
```

- Project #1의 시간 기반 회전과 달리 실제 회전량을 보며 돌기 때문에 바닥 상태에 영향을 받지 않습니다.
- `normalize_angle`(`atan2(sin, cos)`)로 ±180° 경계를 넘을 때 각도 차이가 튀지 않게 합니다.

**③ 탈출: 진동 카운터**

```python
if self.pre_angle != 0 and turn_dir != self.pre_angle:
    self.changed += 1                    # 회전 방향이 바뀔 때마다 +1
if self.changed >= 2:                    # 좌우로 흔들리는 상태
    turn_dir = self.pre_angle            # 직전 방향 유지
    self.target_yaw = ... + turn_dir * math.pi / 2
```

- 직진에 성공하면 카운터를 초기화하므로, 막힌 상태가 이어질 때만 탈출이 동작합니다.
- 회전각을 무작위(30°~90°)로 두어 같은 자리를 반복해서 맴도는 것을 막고, 매핑할 때 다양한 방향을 탐색합니다.

### 4-5. 파라미터

| 변수 | 값 | 의미 |
| --- | --- | --- |
| `front_threshold` | 0.25 m | 정면 막힘 판단 거리 |
| `linear_speed` | 0.2 m/s | 직진 속도 |
| `angular_speed` | 0.5 rad/s | 회전 속도 |
| `yaw_tolerance` | 0.05 rad | 회전 완료 판단 오차 |
| `min/max_rotation_angle` | π/6 ~ π/2 | 일반 회전각 범위 (30°~90°) |

### 4-6. 실행 방법

```bash
# 터미널 1: Gazebo custom_world + SLAM Toolbox + RViz2 + 탈출 노드
ros2 launch 8_custom_config custom_slam.launch.py
```

`custom_slam.launch.py`는 Gazebo(`custom_world`), `slam_toolbox`(online async), RViz2를 띄우고,
새 터미널에서 `3_lidar`의 탈출 노드를 실행합니다. 노드만 따로 실행하려면:

```bash
ros2 run 3_lidar simple_escape
```

지도 저장 (launch를 끄기 전에):

```bash
ros2 run nav2_map_server map_saver_cli -f ~/robot_navigation/colcon_ws/map/custom_world
```

- 시연 영상: [2.lidar_escape.mp4](./docs/videos/2.lidar_escape.mp4)

<br>

## 5. Part 3. narrow_world 자율주행 (Costmap, MPPI 튜닝)

### 5-1. 환경 분석

`narrow_world`는 가운데 방에서 동·서·남·북 네 복도가 각 방으로 이어지는 구조이고, 복도마다 폭이 다릅니다.

| 복도 | 목표 방 좌표 | 통로 폭 | 특징 |
| --- | --- | --- | --- |
| N (+x) | (6.9, 0) | 0.75 m | (2.8, ±0.33)에 0.35 m 장애물 2개 → **남는 틈 0.31 m** |
| S (−x) | (−6.9, 0) | 1.00 m | – |
| E (−y) | (0, −6.9) | 1.25 m | – |
| W (+y) | (0, 6.9) | 1.50 m | 복도 끝 (0, 4.1)에 장애물 |

**문제:** 기본 설정 `robot_radius: 0.22`는 로봇을 지름 0.44 m 원으로 취급하므로, 0.31 m 틈은 경로 계획 단계에서부터 막힙니다.
실제 TurtleBot3 Burger는 폭 0.18 m(바퀴 바깥 기준)인 사각형이라 틈 안에서 좌우 여유가 약 6.5 cm 있습니다.

### 5-2. Costmap 튜닝

| 파라미터 | Global | Local | 이유 |
| --- | --- | --- | --- |
| `robot_radius` → `footprint` | 0.22 → 사각형 | 같음 | 원형은 가장 먼 모서리 기준이라 옆으로 불필요하게 넓음 |
| `resolution` | 0.05 → **0.025** | 0.05 → **0.025** | 5 cm 격자 오차가 좌우 여유 6.5 cm를 거의 다 잡아먹음 |
| `inflation_radius` | 0.70 → **0.50** | 0.70 → **0.20** | Global은 중앙 경로 유도, Local은 틈을 막지 않게 |
| `cost_scaling_factor` | 3.0 → **3.5** | 3.0 → **5.0** | Local은 벽 바로 옆에서만 비용이 급하게 오르게 |
| `CostCritic.consider_footprint` | – | false → **true** | MPPI가 중심점이 아니라 사각형 전체로 충돌 검사 |

**footprint**

```yaml
footprint: "[[0.045, 0.09], [0.045, -0.09], [-0.11, -0.09], [-0.11, 0.09]]"
```

- URDF 충돌 형상(바퀴 바깥 y ±0.0895 m, 몸체 뒤끝 x −0.102 m)에 맞춘 사각형입니다.
  Burger는 몸체가 회전 중심보다 3.2 cm 뒤에 있어서 앞쪽보다 뒤쪽이 깁니다.
- 시행착오
  - 반경 0.13(실제 외접 반경 0.124 m 기준): 장애물이 한 칸씩 두껍게 잡혀 틈 전체가 lethal → `Failed to create plan`
  - 반경 0.10: 틈에 한 칸짜리 길만 남아 센서 노이즈에 따라 경로 계획이 성공과 실패를 반복
  - 사각형 footprint: 틈 안의 통과 가능 영역이 1칸에서 3칸으로 넓어짐

**resolution 0.025**

footprint를 적용한 뒤 경로 계획은 성공했지만 컨트롤러가 `Optimizer fail to compute path`를 냈습니다.
costmap은 레이저가 닿은 지점이 속한 칸 전체를 장애물로 칠하므로, 5 cm 격자에서는 장애물이 최대 5 cm 두꺼워져
좌우 여유가 1~2 cm만 남고 사각형이 lethal 칸에 닿아 모든 궤적이 충돌로 판정됐습니다. 2.5 cm로 줄여 이 오차를 절반으로 줄였습니다.
(Local costmap은 3×3 m 창이라 120×120칸으로 계산 부담이 크지 않습니다.)

**inflation_radius: Global과 Local을 다르게 둔 이유**

| | Global costmap | Local costmap |
| --- | --- | --- |
| 역할 | 경로 계획 ("어디로 갈지") | 실제 주행, MPPI 궤적 평가 ("지금 지나갈 수 있는지") |
| 설정 | 넓고 완만하게 (0.50 / 3.5) | 좁고 가파르게 (0.20 / 5.0) |
| 효과 | 0.7은 가장 좁은 복도 반폭(0.375 m)보다 커서 복도 전체가 고비용이 되고 중앙과 벽 근처의 차이가 사라짐. 0.5로 줄여 복도 안에 비용 경사를 만들고, 플래너가 통로 중앙으로 경로를 만들게 함 | 처음 0.30을 적용했을 때 N 복도 장애물 앞에서 `Optimizer fail`과 `Failed to make progress`가 반복됨. 틈 중앙이 양쪽 장애물에서 0.155 m밖에 떨어져 있지 않아 0.20으로 낮춤 |

### 5-3. MPPI 컨트롤러 튜닝

**속도와 샘플 수**

| 파라미터 | 변경 | 이유 |
| --- | --- | --- |
| `vx_max` | 0.5 → **0.3** | 좁은 복도와 코너에서 벽 충돌, 오버슈트 감소 |
| `vx_min` | −0.35 → **−0.2** | 방향 보정용 짧은 후진만 허용 |
| `wz_max` | 1.9 → **1.5** | 회전 흔들림 감소 |
| `batch_size` | 2000 (유지) | 1000으로 줄였더니 좁은 틈을 지나는 궤적이 샘플에 아예 뽑히지 않아 `Optimizer fail` 발생 |

**Progress Checker**

| 파라미터 | 변경 | 이유 |
| --- | --- | --- |
| `required_movement_radius` | 0.5 → **0.25** | 속도를 낮췄고 좁은 틈에서는 더 천천히 움직임 |
| `movement_time_allowance` | 10.0 → **20.0** | VM에서 Gazebo 실시간 비율이 0.3~1.0으로 흔들려, 정상 통과 중에도 `Failed to make progress`로 중단됨 |

**Critic 가중치와 조합**

| Critic | 변경 | 역할 |
| --- | --- | --- |
| `CostCritic` | 3.81 → **5.0** | 장애물(고비용 영역) 회피 |
| `PathAlignCritic` | 14.0 → **10.0** | 전역 경로에 붙어 가기 |
| `PathFollowCritic` | 5.0 → **6.0** | 경로를 따라 앞으로 진행 |
| `ConstraintCritic` 4.0, `GoalCritic` 5.0, `GoalAngleCritic` 3.0, `PreferForwardCritic` 5.0, `PathAngleCritic` 2.0 | 유지 | |

MPPI는 샘플 궤적마다 **모든 critic 비용을 더해** 합이 가장 작은 궤적 쪽으로 제어합니다.
그래서 개별 값보다 **critic 사이의 비율**이 주행 성향을 결정합니다.

- **경로 추종 대 장애물 회피:** 튜닝 전 `PathAlign : Cost = 14 : 3.81`로 경로에 붙으려는 힘이 압도적이어서,
  경로가 장애물에 가까우면 로봇도 그대로 붙어 지나갔습니다. `10 : 5`로 바꿔 회피 비중을 높였습니다.
- **부작용 보완:** 회피 비중만 키우면 좁은 틈 앞에서 추종과 회피가 상쇄되어 로봇이 망설이거나 멈춥니다.
  `PathFollowCritic`을 함께 올려 앞으로 나아가는 힘으로 균형을 맞췄습니다.
- **목표 근처 역할 분담:** `GoalCritic`(1.4 m 이내), `GoalAngleCritic`(0.5 m 이내)은 목표 근처에서만 작동합니다.
  복도 주행 중에는 Path 계열이, 방에 도착할 때는 Goal 계열이 주도하는 구조를 유지했습니다.
- **전진 선호:** `PreferForwardCritic`을 유지하고 `vx_min`을 −0.2로 제한해, 막다른 방에서 짧게 후진해 방향을 고칠 수는 있되
  후진 주행이 길어지지 않게 했습니다.

**추가 조정 기준**

| 증상 | 조정 |
| --- | --- |
| N 복도 장애물에 부딪힘 | Local `inflation_radius` 0.20 → 0.25, 또는 `CostCritic` 5 → 6 |
| 좁은 틈 앞에서 멈춤 | Local `inflation_radius` 0.20 → 0.18, 또는 `PathFollowCritic` 6 → 8 |
| 전역 경로가 벽에 붙어 계획됨 | Global `inflation_radius` 0.50 → 0.60 |
| 좌우로 흔들리며 주행 | `temperature` 0.3 → 0.2, 또는 `wz_max` 낮추기 |

### 5-4. 실행 방법

튜닝한 파라미터는 `11_bt/config/nav2_params.yaml`에 있습니다.

```bash
# 터미널 1: Gazebo narrow_world (가운데 방에서 시작)
ros2 launch 9_navigation my_nav_world.launch.py world:=narrow_world.world x_pose:=0.0 y_pose:=0.0
```

```bash
# 터미널 2: RViz2
rviz2
```

```bash
# 터미널 3: Nav2
ros2 launch 11_bt nav_bringup_bt.launch.py \
    map:=$HOME/robot_navigation/colcon_ws/map/narrow_map.yaml \
    use_sim_time:=true autostart:=true
```

RViz2에서 2D Pose Estimate로 초기 위치를 잡은 뒤, 2D Goal Pose로 네 방
(6.9, 0), (−6.9, 0), (0, 6.9), (0, −6.9)에 차례로 목표를 줍니다.

- 시연 영상: [3.narrow_world.mp4](./docs/videos/3.narrow_world.mp4)

<br>

## 6. Part 4. Behavior Tree 실패 복구

자세한 트리 설명, 파일 설명, 실행 방법은 [Project02 README](../Project02/README.md)에 정리했습니다. 여기서는 요약만 적습니다.

![수정한 Behavior Tree](./docs/images/4.bt_screenshot.png)

| 실패 원인 | 판단 근거 | 복구 행동 |
| --- | --- | --- |
| 위치 추정 오류 | 경로 계획 실패 (`WouldAPlannerRecoveryHelp`) | costmap 초기화 → 360° 회전 → AMCL 재수렴 → 재계획 |
| 경로 위 장애물 | 경로 추종 실패 (`WouldAControllerRecoveryHelp`) | local costmap 초기화 → 30 cm 후진 → 3초 대기 → 재계획 |
| 그 외 | – | 5초 대기 |

원본 트리의 `RoundRobin`(원인과 상관없이 복구를 순서대로 돌려 씀)을 원인별로 고르는 `Fallback`으로 바꿨습니다.
복구가 끝나면 바깥 `RecoveryNode`가 정상 주행 가지를 다시 실행하므로 재계획과 주행 재개가 자동으로 이어집니다.

```bash
ros2 launch 9_navigation my_nav_world.launch.py
rviz2
ros2 launch 11_bt nav_bringup_bt.launch.py \
    map:=$HOME/robot_navigation/colcon_ws/map/custom_world.yaml use_sim_time:=true autostart:=true
```

- 시연 영상: [4.Project02_bt.mp4](./docs/videos/4.Project02_bt.mp4)

<br>

## 7. Part 5. 실제 로봇 하드웨어 자율주행

### 7-1. Gazebo가 하던 일을 실제 로봇에서 무엇이 대신하는가

| Gazebo가 하던 일 | 실제 로봇에서 대신하는 것 | 토픽 · 주기 |
| --- | --- | --- |
| LiDAR 센서 플러그인 | ESP32 `lidar_task`: LD06 패킷을 360개 거리 배열(LaserScan)로 변환 | `/scan` · 약 10 Hz |
| DiffDrive 플러그인의 `/odom` | ESP32 `control_task`: 엔코더 이동거리 + IMU 회전량 적분 | `/odom` · 20 Hz |
| DiffDrive 플러그인의 TF | PC `odom_dynamic_tf` 노드 | `odom → base_footprint` |
| 모터 구동 | `control_task`: 목표 바퀴 속도 → Feedforward + PI → PWM | `/cmd_vel` 구독 |
| `/clock` (sim time) | `rmw_uros_sync_session`으로 ESP32 시계를 PC 시계에 동기화 | 10초마다 재동기화 |

### 7-2. ROS2–MCU 파이프라인

```
  ESP32 (micro-ROS, WiFi UDP)                      PC (ROS2 Jazzy)
  ─────────────────────────────                    ─────────────────────────────────────
  LiDAR UART ──> lidar_task ──┐                    micro_ros_agent (udp4 :8888)
                              ├─ /scan (~10 Hz) ──> slam_toolbox / AMCL / costmap
  Encoder ISR ─┐              │
  IMU gyro z ──┴> control_task┼─ /odom (20 Hz) ───> odom_dynamic_tf ─> TF odom→base_footprint
                    ▲         │                     Nav2 (bt_navigator, planner, controller)
  모터 PWM <────────┘         │
                              └─ /cmd_vel <──────── Nav2 MPPI → velocity_smoother → collision_monitor
```

**TF 트리**

```
map ──(AMCL 또는 slam_toolbox)──> odom ──(odom_dynamic_tf)──> base_footprint
    ──(robot_state_publisher, pcb_robot.urdf)──> base_link (z 0.0325) ──> base_scan (x 0.064, z 0.0642)
```

- `odom → base_footprint`: 오도메트리가 담당. 빠르고 부드럽지만 시간이 지나면 오차가 쌓임
- `map → odom`: AMCL(자율주행) 또는 slam_toolbox(매핑)가 LiDAR 스캔을 맵에 맞춰 쌓인 오차를 보정

### 7-3. 오도메트리 계산 (`control_task`)

| 단계 | 계산 |
| --- | --- |
| ① 바퀴 이동거리 | `distance[i] = ENCODER_SIGN[i] × Δcount × METER_PER_COUNT`<br>`METER_PER_COUNT = 2π × 0.0325 / (2083 × 4)` (4체배 쿼드러처) |
| ② 좌·우 평균 | `d_L = (FL + RL) / 2`, `d_R = (FR + RR) / 2` |
| ③ 이동·회전 | `d = (d_L + d_R) / 2`, `Δθ = (d_R − d_L) / EFFECTIVE_TRACK` |
| ④ IMU 보정 | IMU가 정상이면 `Δθ = (gyro_z − bias) × dt`로 대체 |
| ⑤ 적분 (중간각) | `x += d·cos(θ + Δθ/2)`, `y += d·sin(θ + Δθ/2)`, `θ += Δθ` |

- **왜 회전량은 IMU인가:** 4륜 skid-steer는 제자리 회전할 때 바퀴가 옆으로 미끄러집니다.
  엔코더로 계산한 회전량은 실제보다 크게 나오므로, 미끄러짐과 상관없이 실제 회전 속도를 재는 자이로(MPU, ±250 °/s)를 씁니다.
  부팅 직후 약 1초 동안 자이로 영점(bias)을 잡으므로 이때 로봇을 움직이면 안 됩니다.
- **EFFECTIVE_TRACK = 0.145 × 1.4:** 미끄러짐 때문에 실제로 회전에 쓰이는 바퀴 간격이 기구적 간격보다 큽니다.
  IMU가 있으면 오도메트리 회전에는 쓰이지 않고, 명령 회전 속도를 바퀴 속도로 바꿀 때만 쓰입니다.
- **중간각 적분:** 한 주기 동안 방향이 바뀐 것을 반영해 직선과 곡선 모두에서 오차를 줄입니다.

### 7-4. 모터 속도 제어

```
cmd_vel (v, ω)
  → 목표 바퀴 속도  v_L = v − ω·EFFECTIVE_TRACK/2,  v_R = v + ω·EFFECTIVE_TRACK/2
  → 측정 속도 저역통과 필터  v̂ = 0.6·v̂ + 0.4·(d/dt)        (엔코더 양자화 노이즈 감소)
  → PWM = Feedforward(180 / 0.30 × v_target) + Kp·e + Ki·∫e
  → 0 ~ 230 범위 제한, 데드존 보정(MOTOR_MIN_PWM 45)
```

| 상수 | 값 | 의미 |
| --- | --- | --- |
| `SPEED_FF` | 180 / 0.30 | 0.30 m/s ≈ PWM 180 (feedforward) |
| `SPEED_KP`, `SPEED_KI` | 300, 800 | PI 게인 |
| `SPEED_I_LIMIT` | 100 | 적분항 최대 PWM (windup 방지) |
| `MOTOR_MIN_PWM` | 45 | 이보다 작으면 바퀴가 안 도는 데드존 |
| `MOTOR_MAX_PWM` | 230 | 8bit PWM(0~255) 중 사용할 최대값, 5 kHz |
| `CMD_TIMEOUT_US` | 0.5 s | `/cmd_vel`이 끊기면 정지 (안전) |

### 7-5. 펌웨어 구조 (`firmware/esp32/main/main.cpp`)

**RTOS task**

| Task | 코어 · 우선순위 | 주기 | 역할 |
| --- | --- | --- | --- |
| `encoder_isr` | ISR | 4개 바퀴 A/B 상 모든 edge | 이전·현재 A/B 상태로 `transition_table`을 찾아 count ±1. `portMUX` spinlock으로 보호 |
| `control_task` | core 1 · **7 (최고)** | 50 Hz (`vTaskDelayUntil`) | 오도메트리 적분, 속도 PI 제어, PWM 출력, 1초마다 디버그 로그 |
| `lidar_task` | core 1 · 6 | 패킷 수신 시 | UART2 230400 baud, 패킷 파싱, 360° 버퍼 |
| `micro_ros_task` | core 0 · 5 | odom 타이머 20 Hz | node, `/scan`·`/odom` 발행, `/cmd_vel` 구독, executor, 시간 재동기화 |

**설계 원칙**

- **control_task가 최고 우선순위:** 제어 주기가 밀리면 적분 시간 간격이 틀어져 위치가 틀어지고, 모터 제어도 늦어집니다.
- **코어 분리:** ESP32의 WiFi 스택은 core 0에서 동작합니다. 통신(micro-ROS)을 core 0, 센서·제어를 core 1에 두어 통신 지연이 제어 주기를 흔들지 않게 했습니다.
- **콜백은 저장만:** `/cmd_vel` 콜백은 목표 속도와 수신 시각만 저장하고, 실제 제어는 일정 주기로 도는 `control_task`가 합니다.
- **공유 데이터 보호:** 엔코더 count와 속도 명령은 ISR·task가 동시에 접근하므로 spinlock(`portENTER_CRITICAL`), 오도메트리와 스캔 버퍼는 mutex(`xSemaphoreTake`)로 보호합니다.

**LiDAR 패킷 처리 (LD06)**

```
Byte 0      : Header 0x54
Byte 1      : VerLen 0x2C
Byte 2~3    : 회전 속도
Byte 4~5    : 시작 각도 (0.01° 단위)
Byte 6~41   : 측정점 12개 × (거리 2 byte + 신뢰도 1 byte)
Byte 42~43  : 끝 각도
Byte 44~45  : timestamp
Byte 46     : CRC
```

1. `0x54 0x2C`로 47 byte 패킷의 시작을 동기화합니다.
2. 시작~끝 각도를 11등분해 12개 점의 각도를 계산합니다.
3. 각도가 360° → 0°로 넘어가면 한 바퀴 완료로 보고, 공유 버퍼로 복사하고 스캔 시작·끝 시각을 기록합니다.
4. LiDAR는 raw 180°가 정면이고 시계 방향으로 증가합니다. ROS LaserScan(정면 0°, 반시계 +, `angle_min = −180°`)에 맞추기 위해 `index = (360 − raw) % 360`으로 변환합니다.
5. 거리 0, 신뢰도 10 미만, 0.03~12 m 범위 밖의 값은 버립니다.
6. `/scan`의 stamp는 첫 측정점 시각(현재 시각 − 스캔 경과 시간)으로 넣어 TF와 시각을 맞춥니다.

### 7-6. 실행 방법

**① ESP-IDF 설치 (처음 한 번)**

```bash
echo "deb [trusted=yes] https://dl.espressif.com/dl/eim/apt/ stable main" | sudo tee /etc/apt/sources.list.d/espressif.list
sudo apt update && sudo apt install eim
eim                     # ESP-IDF v5.5.x 설치

# ESP-IDF 환경 활성화 스크립트 등록
chmod +x ~/robot_navigation/scripts/idfsh
sudo ln -s ~/robot_navigation/scripts/idfsh /usr/local/bin/idfsh
```

> `scripts/idfsh`는 `$HOME/.espressif/tools/activate_idf_v5.5.5.sh`를 실행합니다. 설치한 버전이 다르면 파일 이름을 맞춰 주세요.

시리얼 포트 권한:

```bash
sudo usermod -a -G dialout $USER     # 이후 재부팅
```

**② micro-ROS Agent 빌드 (처음 한 번)**

```bash
cd ~/robot_navigation/colcon_ws
git clone -b jazzy --depth 1 https://github.com/micro-ROS/micro_ros_setup.git src/micro_ros_setup
rosdep install --from-paths src --ignore-src -y
colcon build --symlink-install --packages-select micro_ros_setup
source install/setup.bash
ros2 run micro_ros_setup create_agent_ws.sh
ros2 run micro_ros_setup build_agent.sh
source install/setup.bash
```

**③ 펌웨어 빌드와 업로드**

`main.cpp`의 `ROS_DOMAIN_ID`를 PC의 `echo $ROS_DOMAIN_ID` 값(비어 있으면 0)과 맞춥니다.

```bash
idfsh
cd ~/robot_navigation/firmware/esp32
idf.py set-target esp32
idf.py reconfigure
idf.py menuconfig
```

`menuconfig`에서 다음을 **자신의 환경에 맞게** 입력합니다. (레포의 `sdkconfig.txt`는 값을 지워 둔 참고용입니다.)

- micro-ROS Settings → network interface: **WLAN**
- WiFi SSID / Password: PC와 같은 네트워크
- micro-ROS Agent IP: PC의 `hostname -I` 결과
- micro-ROS Agent Port: **8888**

```bash
idf.py build
idf.py -p /dev/ttyUSB0 flash monitor
```

**④ 하드웨어 보정 (처음 한 번, monitor 로그로 확인)**

| 순서 | 확인 방법 | 틀렸을 때 |
| --- | --- | --- |
| 1. 엔코더 방향 | 로봇을 손으로 앞으로 밀면 1초마다 찍히는 `enc FL= FR= RL= RR=`가 모두 증가해야 함 | 감소하는 바퀴의 `ENCODER_SIGN` 부호 반전 |
| 2. 모터 방향 | `ros2 run teleop_twist_keyboard teleop_twist_keyboard`에서 `i`를 누르면 앞으로 가야 함 | `set_motor()`의 IN1/IN2 교체 또는 `drive()` 인자 부호 반전 |
| 3. 자이로 방향 | 위에서 봤을 때 반시계로 돌리면 로그의 `th`가 증가해야 함 | `GYRO_Z_SIGN = -1` |
| 4. 회전 보정 | 제자리 한 바퀴 돌렸을 때 `th` 변화가 실제와 다름 | `EFFECTIVE_TRACK` 조정 |
| 5. 저속 구동 | 느린 명령에서 바퀴가 안 돎 | `MOTOR_MIN_PWM` 올리기 |

확인: `ros2 topic hz /scan`(약 10 Hz), `ros2 topic hz /odom`(20 Hz)

**⑤ 매핑**

```bash
# Agent, TF, slam_toolbox, Nav2, RViz2를 한 번에 실행 (실행 후 ESP32 리셋 버튼을 눌러 Agent에 다시 연결)
ros2 launch final_project full_navigation.launch.py slam:=True

# 다른 터미널: 키보드로 주행
ros2 run teleop_twist_keyboard teleop_twist_keyboard

# 지도 저장 (launch를 끄기 전에)
ros2 run nav2_map_server map_saver_cli -f ~/robot_navigation/colcon_ws/map/final_map
```

**⑥ 자율주행**

```bash
ros2 launch final_project full_navigation.launch.py
# 다른 지도를 쓰려면 map:=/경로/지도.yaml
```

RViz2에서 2D Pose Estimate로 초기 위치를 잡은 뒤 2D Goal Pose를 줍니다.

**`full_navigation.launch.py` 인자**

| 인자 | 기본값 | 설명 |
| --- | --- | --- |
| `slam` | `False` | `True`: slam_toolbox로 매핑, `False`: 저장한 지도 + AMCL |
| `map` | `~/robot_navigation/colcon_ws/map/final_map.yaml` | 자율주행 지도 |
| `params_file` | `final_project/config/nav2_params.yaml` | 실제 로봇용 Nav2 파라미터 |
| `bt_xml` | `~/robot_navigation/colcon_ws/behavior_trees/nav_to.xml` | Part 4의 수정한 BT |
| `rviz_config` | `~/robot_navigation/colcon_ws/rviz/final_config.rviz` | RViz 설정 |
| `agent` | `true` | micro_ros_agent를 함께 실행할지 (② 빌드 필요) |
| `agent_port` | `8888` | menuconfig의 Agent Port와 같아야 함 |

### 7-7. `final_project` 패키지

| 파일 | 설명 |
| --- | --- |
| `final_project/odom_dynamic_tf.py` | `/odom`을 받아 `odom → base_footprint` TF를 발행. MCU가 동기화한 stamp를 그대로 써서 `/scan`과 TF 시각을 맞춤. `/odom`은 best effort(`qos_profile_sensor_data`)로 구독해 WiFi 지연 시 오래된 메시지를 쌓지 않음 |
| `launch/pcb_robot_state_publisher.launch.py` | `pcb_robot.urdf`로 `base_footprint → base_link → base_scan` 고정 TF 발행 |
| `launch/nav_bringup_final.launch.py` | Nav2 bringup. `slam` 인자에 따라 slam_toolbox 또는 map_server + AMCL 실행 |
| `launch/full_navigation.launch.py` | Agent, robot_state_publisher, odom_dynamic_tf, Nav2, RViz2를 한 번에 실행 |
| `config/nav2_params.yaml` | 실제 로봇용 Nav2 파라미터 (footprint 0.24 × 0.18 m, `vx_max` 0.2, `wz_max` 1.0). `use_sim_time`은 launch에서 `false`로 넘김 |
| `urdf/pcb_robot.urdf` | PCB 로봇 형상과 LiDAR 장착 위치 |

### 7-8. 결과

| 단계 | 결과 |
| --- | --- |
| 펌웨어 빌드·업로드, micro-ROS 연결 | 성공 |
| `/scan`, `/odom` 수신 | 성공 |
| 키보드 주행 | 성공 |
| SLAM 매핑, 지도 저장 | 성공 |
| 저장한 지도 위 Nav2 자율주행 | **실패** |

![실제 로봇으로 만든 지도](./docs/images/5.final_map.png)

- 매핑 영상: [5.로봇 매핑 영상.mp4](./docs/videos/5.로봇%20매핑%20영상.mp4)
- 지도 파일: `robot_navigation/colcon_ws/map/final_map.yaml`, `final_map.pgm` (132 × 114칸, 5 cm 격자)

### 7-9. 자율주행 실패 분석 (원인 추정)

정확한 원인은 확인하지 못했고, 아래는 추정입니다.

1. **지도에 벽이 적게 잡힘:** 저장한 지도에서 장애물 칸은 57칸, 빈 칸은 968칸입니다.
   빈 공간은 방사형으로 넓게 잡혔지만 벽은 몇 줄밖에 없습니다. AMCL은 LiDAR 스캔을 지도의 벽과 맞춰 위치를 찾기 때문에,
   기준이 될 벽이 적으면 위치를 제대로 잡지 못합니다.
2. **4륜 미끄러짐으로 인한 오도메트리 오차:** 회전량은 IMU로 보정했지만 직진 거리와 미끄러짐 오차는 남아 AMCL을 더 불안정하게 만들 수 있습니다.
3. **모터 데드존:** Nav2가 보내는 느린 속도 명령이 실제로 바퀴를 돌리기 시작하는 최소 PWM보다 작으면 바퀴가 돌지 않고,
   progress checker가 `Failed to make progress`로 목표를 중단할 수 있습니다.

**다음에 시도할 것**

1. 로봇을 벽을 따라 천천히 더 넓게 돌리면서 벽이 많이 잡힌 지도를 다시 만들기
2. teleop로 아주 느린 속도에서도 바퀴가 도는지 확인하고 `MOTOR_MIN_PWM` 조정
3. `ros2 topic echo /amcl_pose`와 RViz2의 파티클로 AMCL이 수렴하는지 확인
4. Nav2 파라미터(footprint, 속도, inflation)를 실제 로봇 크기와 속도에 맞게 다시 튜닝

<br>

## 8. 제출 파일

| 경로 | 설명 |
| --- | --- |
| `robot_navigation/colcon_ws/src/` | 최종 ROS2 패키지 (config, launch, models 포함) |
| `robot_navigation/firmware/esp32/main/main.cpp` | MCU 펌웨어 |
| `robot_navigation/firmware/esp32/CMakeLists.txt`, `main/CMakeLists.txt` | ESP-IDF 빌드 설정 |
| `docs/최종 프로젝트 발표.pdf` | 발표 자료 |
| `docs/videos/1~5` | 시연 영상 |
| `docs/images/` | FSM 다이어그램, BT 스크린샷, 실제 지도 |

<br>

## 9. 문제 해결

| 증상 | 원인 | 해결 |
| --- | --- | --- |
| `Couldn't open input XML file: $HOME/...` 후 목표가 거절됨 | yaml 안의 `$HOME`은 실제 경로로 바뀌지 않음 | `$(find-pkg-share 11_bt)/...` 사용, launch에서 `allow_substs=True` |
| yaml이나 BT를 고쳤는데 적용이 안 됨 | launch는 `install` 복사본을 읽음 | 다시 `colcon build` |
| `Timed out waiting for transform from base_link to map` | AMCL은 초기 위치를 받기 전까지 `map` 프레임을 만들지 않음 | RViz2에서 2D Pose Estimate |
| N 복도에서 `Failed to create plan` | `robot_radius`가 틈보다 큼 | 사각형 footprint + resolution 0.025 |
| N 복도에서 `Optimizer fail to compute path` | Local inflation이 틈 전체를 막음, 또는 `batch_size` 부족 | Local inflation 0.20, `batch_size` 2000 |
| 정상 주행 중 `Failed to make progress` | 느린 속도와 VM 실시간 비율 저하 | progress checker 20초 / 0.25 m |
| ESP32가 Agent에 연결되지 않음 | Agent보다 먼저 부팅됨, IP·포트·Domain ID 불일치 | launch 실행 후 ESP32 리셋, menuconfig와 `ROS_DOMAIN_ID` 확인 |
| `/scan`은 오는데 SLAM이 스캔을 버림 | `/scan`과 TF 시각이 안 맞음 | MCU 시간 동기화 확인, `odom_dynamic_tf`가 `/odom` stamp를 그대로 쓰는지 확인 |

<br>

## 10. 한계와 개선 방향

- **Part 2:** 반응형 회피라 지도를 효율적으로 다 채우지 못하고, 같은 곳을 여러 번 지날 수 있습니다. 프런티어 기반 탐색으로 개선할 수 있습니다.
- **Part 3:** 튜닝 값이 `narrow_world`의 0.31 m 틈에 맞춰져 있어, 넓은 환경에서는 Local inflation이 작아 벽에 가깝게 붙을 수 있습니다.
- **Part 4:** 실패 원인을 "어느 단계에서 실패했나"로 추정하는 방식이라, 위치가 틀려도 주행 중에 실패하면 장애물 복구가 실행됩니다.
  에러 코드별 분기(`AreErrorCodesPresent`)와 `ReinitializeGlobalLocalization`으로 개선할 수 있습니다.
- **Part 5:** 실제 로봇 자율주행은 성공하지 못했습니다. 7-9의 원인 추정을 하나씩 확인하는 것이 다음 단계입니다.
