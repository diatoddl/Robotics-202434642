# Project 2 — Behavior Tree 실패 복구
 
**202434642 유주원**
 
Nav2의 기본 Behavior Tree(`navigate_to_pose_w_replanning_and_recovery.xml`)를 Groot2로 수정하여,
경로 계획이나 경로 추종이 실패했을 때 **실패 원인에 맞는 복구 행동을 골라 실행**한 뒤
다시 경로를 계획하고 주행을 이어가도록 만든 프로젝트입니다.
 
- 시뮬레이션: TurtleBot3 Burger, Gazebo Harmonic, `custom_world.world`
- 수정한 트리: [`nav_to.xml`](./nav_to.xml)
- 시연 영상: [`Project02_bt.mp4`](./Project02_bt.mp4)
- 사용한 ROS2 패키지: [`FinalProject/robot_navigation/colcon_ws/src/11_bt`](../FinalProject/robot_navigation/colcon_ws/src/11_bt)
 
<br>
 
## 1. 수정한 트리
 
![수정한 Behavior Tree](./tree_screenshot.png)
 
<br>
 
## 2. 트리 설명
 
### 2-1. 원본 트리 구조
 
```
NavigateRecovery (RecoveryNode, 최대 6번 재시도)
├─ NavigateWithReplanning (PipelineSequence)          ← 정상 주행
│   ├─ ControllerSelector / PlannerSelector
│   ├─ RateController (1 Hz)
│   │   └─ RecoveryNode: ComputePathToPose  ── 실패 시 global costmap 초기화
│   └─ RecoveryNode: FollowPath             ── 실패 시 local costmap 초기화
└─ Sequence                                           ← 복구
    ├─ Fallback: WouldAControllerRecoveryHelp / WouldAPlannerRecoveryHelp
    └─ ReactiveFallback
        ├─ GoalUpdated
        └─ RoundRobin (RecoveryActions)
            1. costmap 전부 초기화
            2. Spin 90°
            3. Wait 5초
            4. BackUp 30 cm
```
 
**원본의 문제점**
 
`RoundRobin`은 실패할 때마다 아래 네 가지 복구 행동을 **순서대로 하나씩** 실행합니다.
실패 원인과 상관없이 돌아가며 실행하기 때문에, 위치 추정이 틀렸는데 후진을 하거나,
장애물에 막혔는데 그 자리에서 기다리기만 하는 등 상황에 맞지 않는 복구가 실행될 수 있습니다.
 
### 2-2. 수정 방향
 
정상 주행 부분(`NavigateWithReplanning`)은 원본 그대로 두고,
복구 부분의 `RoundRobin`만 **실패 원인에 따라 복구를 고르는 `Fallback`(SelectRecovery)** 으로 바꿨습니다.
 
```
ReactiveFallback (RecoveryFallback)
├─ GoalUpdated                        ← 새 목표가 들어오면 복구를 중단하고 바로 새 목표로
└─ Fallback (SelectRecovery)          ← 위에서부터 차례로 시도, 하나라도 성공하면 끝
    ├─ Sequence (Relocalize_Recovery) ← ① 경로 계획 실패 → 위치 추정 오류로 판단
    │   ├─ WouldAPlannerRecoveryHelp
    │   ├─ ClearEntireCostmap (global)
    │   ├─ ClearEntireCostmap (local)
    │   └─ Spin 360°  (spin_dist 6.28, time_allowance 20 s)
    ├─ Sequence (Obstacle_Recovery)   ← ② 경로 추종 실패 → 장애물로 판단
    │   ├─ WouldAControllerRecoveryHelp
    │   ├─ ClearEntireCostmap (local)
    │   ├─ BackUp 0.30 m (0.15 m/s)
    │   └─ Wait 3 s
    └─ Wait 5 s (Wait-Default)        ← ③ 그 외
```
 
### 2-3. 실패 원인별 복구 전략
 
| 실패 원인 | 판단 근거 | 복구 행동 | 왜 이 행동인가 |
| --- | --- | --- | --- |
| 위치 추정 오류 | 경로 계획(`ComputePathToPose`) 실패<br>`WouldAPlannerRecoveryHelp` | costmap 초기화 → **제자리 360° 회전** | AMCL은 LiDAR 스캔을 맵의 벽과 맞춰 위치를 찾는다. 한 바퀴 돌면 모든 방향의 스캔이 모여 파티클이 실제 위치로 다시 수렴한다. 틀린 위치에서 쌓인 costmap 장애물도 지운다. |
| 경로 위 장애물 | 경로 추종(`FollowPath`) 실패<br>`WouldAControllerRecoveryHelp` | local costmap 초기화 → **30 cm 후진** → **3초 대기** | 장애물에 너무 가까우면 컨트롤러가 빠져나갈 궤적을 못 찾는다. 후진으로 공간을 확보하고, 잠깐 기다리는 동안 costmap에 장애물이 다시 반영되면 우회 경로가 계획된다. |
| 그 외 | 위 두 조건 모두 아님 | 5초 대기 | 일시적인 문제(센서 지연 등)가 풀리기를 기다린다. |
 
### 2-4. 복구 후 재계획과 주행 재개
 
복구 행동이 끝나면 가장 바깥의 `NavigateRecovery`(RecoveryNode)가 다시 정상 주행 가지
`NavigateWithReplanning`을 실행합니다. 따라서 **복구 → 재계획 → 주행 재개**가 자동으로 이어지며,
최대 6번까지 재시도한 뒤에도 실패하면 목표를 실패로 종료합니다.
 
### 2-5. 노드 파라미터
 
| 노드 이름 | 노드 종류 | 파라미터 | 의미 |
| --- | --- | --- | --- |
| `Spin360-Relocalize` | Spin | `spin_dist="6.28"`, `time_allowance="20"` | 2π rad(한 바퀴) 회전, 20초 안에 끝나지 않으면 실패 처리 |
| `BackUp-Obstacle` | BackUp | `backup_dist="0.30"`, `backup_speed="0.15"` | 0.15 m/s로 30 cm 후진 |
| `Wait-Obstacle` | Wait | `wait_duration="3.0"` | 3초 대기 |
| `Wait-Default` | Wait | `wait_duration="5.0"` | 5초 대기 |
| `ClearGlobal-Reloc` 등 | ClearEntireCostmap | `service_name` | `global_costmap/clear_entirely_global_costmap` 또는 `local_costmap/clear_entirely_local_costmap` |
 
> 기본 Spin 시간 제한(10초) 안에 360°를 다 돌지 못하는 경우가 있어 `time_allowance`를 20초로 늘렸습니다.
 
<br>
 
## 3. 구현 결과
 
- 경로 위에 장애물을 놓아 경로 추종이 실패하면, `Obstacle_Recovery`가 실행되어 후진·대기 후
  우회 경로로 다시 주행하는 것을 확인했습니다.
- 시연 영상: [`Project02_bt.mp4`](./Project02_bt.mp4)
- 실험 환경: Gazebo의 `custom_world`에 경로를 막는 장애물(검은 원기둥)을 추가한 화면
 
![실험 환경](./map_screenshot.png)
 
<br>
 
## 4. 제출 파일
 
| 파일 | 설명 |
| --- | --- |
| `nav_to.xml` | Groot2로 수정한 NavigateToPose Behavior Tree |
| `tree_screenshot.png` | Groot2에서 본 수정한 트리 |
| `map_screenshot.png` | 장애물을 추가한 Gazebo 실험 환경 |
| `Project02_bt.mp4` | 장애물 실패 복구 시연 영상 |
 
실행에 쓰는 ROS2 패키지 `11_bt`는 [`FinalProject/robot_navigation/colcon_ws/src/11_bt`](../FinalProject/robot_navigation/colcon_ws/src/11_bt)에 있습니다.
 
<br>
 
## 5. 실행 방법
 
### 5-1. 작업 공간 준비
 
이 레포의 `FinalProject/robot_navigation` 폴더를 홈 폴더에 `~/robot_navigation`으로 둡니다.
(launch 파일과 맵 경로가 `~/robot_navigation/colcon_ws`를 기준으로 되어 있습니다.)
 
```bash
git clone https://github.com/diatoddl/Robotics-202434642.git
cp -r Robotics-202434642/FinalProject/robot_navigation ~/robot_navigation
```
 
### 5-2. 빌드
 
```bash
cd ~/robot_navigation/colcon_ws
colcon build --packages-select 9_navigation 11_bt
source install/setup.bash
```
 
### 5-3. 실행 (터미널 3개)
 
새 터미널마다 `source ~/robot_navigation/colcon_ws/install/setup.bash`를 먼저 실행합니다.
 
```bash
# 터미널 1: Gazebo (custom_world)
ros2 launch 9_navigation my_nav_world.launch.py
```
 
```bash
# 터미널 2: RViz2
rviz2
```
 
```bash
# 터미널 3: Nav2 + 수정한 Behavior Tree
ros2 launch 11_bt nav_bringup_bt.launch.py \
    map:=$HOME/robot_navigation/colcon_ws/map/custom_world.yaml \
    use_sim_time:=true autostart:=true
```
 
### 5-4. 수정한 트리가 적용됐는지 확인
 
```bash
ros2 param get /bt_navigator default_nav_to_pose_bt_xml
```
 
결과가 `.../share/11_bt/behavior_trees/edit/nav_to.xml`이면 적용된 것입니다.
 
### 5-5. 실패 상황 재현
 
1. RViz2에서 Fixed Frame을 `map`으로 두고, **2D Pose Estimate**(단축키 `P`)로 로봇의 실제 위치와 방향을 찍습니다.
2. **실패 A: 위치 추정 오류**
   - 2D Pose Estimate를 실제 위치에서 0.5~1 m, 30~90° 정도 틀리게 찍습니다.
     (너무 크게 틀리면 360° 회전만으로는 AMCL이 위치를 찾지 못합니다.)
   - **2D Goal Pose**(단축키 `G`)로 목표를 찍습니다.
   - 기대 동작: 경로 계획 실패 → costmap 초기화 → 360° 회전 → LiDAR 스캔이 맵 벽에 다시 맞음 → 재계획 → 도착
3. **실패 B: 경로 위 장애물**
   - 목표를 찍어 로봇이 출발한 뒤, Gazebo 위쪽 툴바의 상자 아이콘으로 **로봇 바로 앞 좁은 통로**에 장애물을 놓습니다.
     (출발 전에 놓으면 처음부터 우회 경로를 계획해서 복구가 일어나지 않습니다.)
   - 기대 동작: 경로 추종 실패 → local costmap 초기화 → 후진 → 대기 → 우회 경로 재계획 → 도착
4. 터미널 3 로그에 `Spin360-Relocalize`, `BackUp-Obstacle` 같은 노드 이름이나
   behavior_server의 `Running spin`, `Running backup`이 찍히는지 확인합니다.
 
<br>
 
## 6. 주요 파일 설명
 
### 6-1. `11_bt` 패키지 구조
 
```
11_bt/
├── behavior_trees/
│   ├── original/                 # /opt/ros/jazzy에서 복사한 원본 (비교용)
│   │   ├── nav2_tree_nodes.xml
│   │   ├── navigate_to_pose_w_replanning_and_recovery.xml
│   │   └── navigate_through_poses_w_replanning_and_recovery.xml
│   └── edit/                     # 수정본
│       ├── nav2_tree_nodes.xml   # Groot2에서 Nav2 노드를 인식시키는 모델 파일
│       ├── nav_to.xml            # ★ 수정한 NavigateToPose 트리
│       └── nav_thru.xml          # NavigateThroughPoses 트리 (수정 안 함)
├── config/nav2_params.yaml
├── launch/nav_bringup_bt.launch.py
├── package.xml
└── setup.py
```
 
원본 파일은 아래 명령으로 복사했습니다.
 
```bash
cd ~/robot_navigation/colcon_ws/src/11_bt
cp /opt/ros/jazzy/share/nav2_behavior_tree/nav2_tree_nodes.xml behavior_trees/original/
cp /opt/ros/jazzy/share/nav2_bt_navigator/behavior_trees/navigate_to_pose_w_replanning_and_recovery.xml behavior_trees/original/
cp /opt/ros/jazzy/share/nav2_bt_navigator/behavior_trees/navigate_through_poses_w_replanning_and_recovery.xml behavior_trees/original/
cp -r behavior_trees/original/* behavior_trees/edit/
cd behavior_trees/edit
mv navigate_to_pose_w_replanning_and_recovery.xml nav_to.xml
mv navigate_through_poses_w_replanning_and_recovery.xml nav_thru.xml
```
 
### 6-2. `config/nav2_params.yaml`
 
Nav2 전체 파라미터 파일입니다. Behavior Tree와 관련된 부분은 다음과 같습니다.
 
**`bt_navigator` — 사용할 트리 지정 (추가한 2줄)**
 
```yaml
bt_navigator:
  ros__parameters:
    ...
    default_nav_to_pose_bt_xml: "$(find-pkg-share 11_bt)/behavior_trees/edit/nav_to.xml"
    default_nav_through_poses_bt_xml: "$(find-pkg-share 11_bt)/behavior_trees/edit/nav_thru.xml"
```
 
- 이 두 줄이 없으면 bt_navigator는 `/opt/ros/jazzy`에 있는 기본 트리를 씁니다.
- `$(find-pkg-share 11_bt)`는 실행할 때 `install/11_bt/share/11_bt`로 바뀝니다.
  사용자 이름이 경로에 들어가지 않아 **어느 컴퓨터에서든 그대로 동작**합니다.
- `plugin_lib_names`는 비워 둡니다. Jazzy부터는 Nav2 기본 BT 노드 라이브러리가 자동으로 포함되고,
  이 목록에는 직접 만든 커스텀 노드만 넣으면 됩니다. 이번 트리는 기본 노드만 사용했습니다.
 
**`behavior_server` — 복구 행동 등록**
 
```yaml
behavior_server:
  ros__parameters:
    behavior_plugins: ["spin", "backup", "drive_on_heading", "assisted_teleop", "wait"]
```
 
BT의 `Spin`, `BackUp`, `Wait` 노드는 behavior_server에 "실제로 이 동작을 해 달라"고 요청만 합니다.
그래서 behavior_server에 `spin`, `backup`, `wait`가 등록되어 있어야 복구 동작이 실행됩니다.
 
### 6-3. `launch/nav_bringup_bt.launch.py`
 
`nav2_bringup`의 bringup launch를 바탕으로, **`11_bt` 패키지의 `nav2_params.yaml`을 읽도록** 만든 launch 파일입니다.
 
| 인자 | 기본값 | 설명 |
| --- | --- | --- |
| `map` | `''` | 사용할 맵 yaml 경로 (필수로 넘겨야 함) |
| `use_sim_time` | `false` | Gazebo에서는 `true`로 넘겨야 함 |
| `params_file` | `11_bt/config/nav2_params.yaml` | Nav2 파라미터 파일 |
| `slam` | `False` | `True`면 맵 대신 SLAM으로 실행 |
| `autostart` | `true` | Nav2 노드를 자동으로 active 상태로 전환 |
 
- 내부에서 `nav2_bringup`의 `localization_launch.py`(map_server + AMCL)와
  `navigation_launch.py`(planner, controller, behavior_server, bt_navigator 등)를 실행합니다.
- params 파일을 `ParameterFile(..., allow_substs=True)`로 읽기 때문에
  yaml 안의 `$(find-pkg-share 11_bt)` 치환이 동작합니다.
 
### 6-4. `setup.py`
 
트리 파일이 `install` 폴더에 복사되어야 `$(find-pkg-share 11_bt)` 경로로 찾을 수 있습니다.
 
```python
data_files=[
    ...
    ('share/' + package_name + '/launch', glob('launch/*.launch.py')),
    ('share/' + package_name + '/config', glob('config/*.yaml')),
    ('share/' + package_name + '/behavior_trees/edit', glob('behavior_trees/edit/*.xml')),
    ('share/' + package_name + '/behavior_trees/original', glob('behavior_trees/original/*.xml')),
],
```
 
> 트리나 yaml을 수정하면 `colcon build --packages-select 11_bt`로 다시 빌드해야 `install`에 반영됩니다.
 
<br>
 
## 7. 필수 의존성
 
- Ubuntu 24.04, ROS2 Jazzy, Gazebo Harmonic
- Groot2 (트리 수정용)
- ROS2 패키지
 
```bash
sudo apt install ros-jazzy-navigation2 ros-jazzy-nav2-bringup ros-jazzy-nav2-map-server \
                 ros-jazzy-turtlebot3-gazebo ros-jazzy-turtlebot3-description \
                 ros-jazzy-ros-gz ros-jazzy-ros-gz-sim ros-jazzy-ros-gz-bridge ros-jazzy-rviz2
```
 
<br>
 
## 8. 문제 해결 (실제로 겪은 문제)
 
| 증상 | 원인 | 해결 |
| --- | --- | --- |
| `Couldn't open input XML file: $HOME/...` 후 `bt_navigator` 비활성, 목표가 거절됨(`Action server is inactive`) | yaml 안의 `$HOME`은 실제 경로로 바뀌지 않는다 | `$(find-pkg-share 11_bt)` 사용 + launch에서 `allow_substs=True` |
| yaml을 고쳤는데 적용이 안 됨 | launch는 `src`가 아니라 `install`의 복사본을 읽는다 | 다시 빌드 |
| 새로 빌드하면 트리를 못 찾음 | `setup.py`에 behavior_trees 설치 줄이 없었음 | 6-4의 `data_files` 추가 |
| `Timed out waiting for transform from base_link to map` | AMCL은 초기 위치를 받기 전까지 `map` 프레임을 만들지 않는다 | RViz2에서 2D Pose Estimate 지정 (정상 동작) |
 
<br>
 
## 9. 한계와 개선 방향
 
- **원인 판단이 추정입니다.** "경로 계획 실패 = 위치 오류, 경로 추종 실패 = 장애물"로 나눴지만 항상 맞지는 않습니다.
  위치가 틀려도 경로 계획은 성공하고 주행 중에 실패하면 장애물 복구가 실행됩니다.
- **개선 방향**
  - `AreErrorCodesPresent`로 에러 코드별 분기 (예: 시작 위치가 장애물 안(START_OCCUPIED)이면 위치 오류로 판단)
  - 위치가 크게 틀린 경우 `ReinitializeGlobalLocalization`으로 AMCL 파티클을 맵 전체에 다시 뿌린 뒤 회전
 
