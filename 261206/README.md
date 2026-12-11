# 2026.12.06 실습 — Nav2 자율주행, Costmap, Behavior Tree

**202434642 유주원**

## 실습 수행 과정
1. 커스텀 월드에서 로봇을 띄우고, 저장한 지도와 Nav2로 목적지까지 자율주행 (`9_navigation`)
2. RViz2에 지도, 로봇 위치(AMCL), 파티클, 목표 위치, costmap을 표시하도록 설정 (`global_costmap.rviz`)
3. Nav2 설정 파일을 내 패키지로 옮기고 costmap 값(로봇 반지름, 팽창 반경 등)을 바꿔 보며 경로 변화 확인 (`10_costmap`)
4. 경로 계획 알고리즘(Dijkstra, A*)과 로컬 플래너(DWB, TEB, MPPI) 비교
5. Behavior Tree 구조를 배우고, Groot2로 Nav2의 행동 트리 열어 보기 (`11_bt`)

(자세한 필기 내용은 **1206 수업 필기.txt** 파일 참조)

## 적용된 이론 및 기술
- **Nav2**: 지도 위에서 장애물을 피해 목적지까지 이동하는 ROS2 내비게이션 시스템
  - Planner: 목적지까지 전체 경로 계산
  - Controller: 경로를 따라가도록 속도 명령 계산
  - Behavior: 막혔을 때 회복 행동(회전, 후진, 대기)
  - BT Navigator: 위 기능들을 행동 트리로 총괄
- **Costmap**: 주변 환경을 칸마다 비용(위험도)으로 나타낸 지도
  - Free space(이동 가능) / Inflation(장애물 가까울수록 비용 큼) / Lethal(장애물) / No information(모름)
  - Layer: Static(저장된 지도) + Obstacle(LiDAR로 실시간 장애물) + Inflation(장애물 주변을 부풀려 위험 영역 표시)
  - Global costmap: 지도 전체, 전체 경로 계획용 / Local costmap: 로봇 주변 작은 사각형, 실시간 회피용
- **Global planner**
  - Dijkstra: 모든 방향을 고르게 탐색. 최적 경로를 찾지만 연산량이 많음
  - A*: 목적지까지 남은 거리(추정)를 같이 보고 탐색. 빠르지만 최적이 아닐 수 있음
- **Local planner (Controller)**
  - Look-ahead: 경로 위 앞쪽 한 점을 목표로 잡고 곡률을 계산해 속도와 회전량을 정함. 너무 멀면 경로를 벗어나고, 너무 가까우면 주행이 불안정함
  - DWB: 갈 수 있는 여러 경로를 비교해서 고름. 연산량이 적음
  - TEB: 경로를 고무줄처럼 보고 장애물이 밀어내며 최적화. 연산량이 많음
  - MPPI: 무작위 경로를 많이 시뮬레이션하고, 평가 기준(critic)으로 점수를 매겨 고름
- **의사결정 구조**
  - FSM(상태 기계): 상태와 전이로 동작. 단순한 순서에 적합하지만 상태가 늘면 복잡해짐
  - Behavior Tree: 트리 구조로 조건과 예외를 처리. 노드를 추가하거나 바꾸기 쉬움
  - 노드 종류: Sequence(전부 성공해야 성공), Selector/Fallback(하나만 성공하면 성공), Decorator(결과 뒤집기, 반복 등), Recovery(실패하면 회복 행동 후 재시도)
- **설정 파일 관리**: Nav2 기본 launch와 파라미터 파일을 내 패키지로 복사하고, 그 파일을 쓰도록 경로를 바꿈

## 구현 결과
- 커스텀 월드에서 2D Pose Estimate로 시작 위치를 알려 주고, Nav2 Goal로 목적지까지 자율주행하도록 구성함.
- RViz2에서 지도, 로봇 위치, 파티클, 목표 위치, global/local costmap을 함께 볼 수 있도록 설정을 저장함.
- 내 패키지의 Nav2 파라미터로 costmap을 설정하고, 값을 바꿨을 때 위험 영역과 경로가 달라지는 것을 확인함.

## 제출 파일
- `9_navigation/`: 커스텀 월드 + 로봇 생성 launch, Nav2용 브리지 설정(`/cmd_vel` 타입 변경), 로봇 모델
- `10_costmap/`: 내 패키지로 옮긴 Nav2 launch(`nav_bringup_costmap.launch.py`)와 파라미터(`nav2_params.yaml`)
- `11_bt/`: Behavior Tree 실습 패키지
- `global_costmap.rviz`: RViz2 설정 파일
- `1206 수업 필기.txt`: 수업 필기

## 실행 방법
패키지를 워크스페이스의 `src`에 넣고 빌드함. `9_navigation`은 `6_gazebo`(261205)의 월드 파일을 사용함.

```bash
cd ~/robot_navigation/colcon_ws
colcon build --packages-select 6_gazebo 9_navigation 10_costmap 11_bt
source install/setup.bash
```

```bash
# 터미널 1: 커스텀 월드 + 로봇
export TURTLEBOT3_MODEL=burger
ros2 launch 9_navigation my_nav_world.launch.py

# 터미널 2: Nav2 (내 파라미터 사용)
ros2 launch 10_costmap nav_bringup_costmap.launch.py \
    map:=$HOME/robot_navigation/colcon_ws/map/custom_world.yaml use_sim_time:=true

# 터미널 3: RViz2 (저장한 설정)
rviz2 -d global_costmap.rviz
```

RViz2에서 **2D Pose Estimate**로 로봇 위치를 찍은 뒤, **Nav2 Goal**로 목적지를 찍으면 주행을 시작함.

## 필수 의존성
- ROS2 Jazzy, colcon, Python3
- TurtleBot3 시뮬레이션, Gazebo(`ros_gz_sim`, `ros_gz_bridge`), RViz2
- `nav2_bringup`, `nav2_common`, `nav2_rviz_plugins`
- Groot2 (Behavior Tree 확인)

## 참고 사항
- Nav2는 2D Pose Estimate로 시작 위치를 알려 줘야 costmap과 파티클이 생기고, 목적지를 줘야 움직인다.
- 토픽은 이름, 메시지 타입, QoS가 모두 맞아야 통신된다. Nav2는 `/cmd_vel`을 `Twist`로 보내서 브리지 설정도 `Twist`로 바꿨다.
- RViz2 설정: Map은 Durability를 Transient Local로, ParticleCloud는 Reliability를 Best Effort로 맞춘다.
- 지도 파일은 PGM이 아니라 YAML 경로를 넣는다.
- costmap 값은 실행 중에 `ros2 param set`으로 바로 바꿔 볼 수 있다. (예: `/global_costmap/global_costmap robot_radius`)
- 팽창 반경(inflation_radius)이 너무 크면 좁은 길을 못 지나가고, 너무 작으면 벽에 바짝 붙어 다닌다.
