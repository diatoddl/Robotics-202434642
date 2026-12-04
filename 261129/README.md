# 2026.11.29 실습 — TF, LiDAR 점 지도

**202434642 유주원**

## 실습 수행 과정
1. 정적 TF: 로봇 몸체(`hello_base_link`) 기준으로 레이저와 IMU 위치를 고정해서 브로드캐스트 (`tf_static`)
2. 동적 TF: `hello_odom` 기준으로 로봇 몸체가 원을 그리며 움직이도록 계속 브로드캐스트 (`tf_dynamic`)
3. TF 리스너: 한 좌표계의 점을 다른 좌표계 기준 좌표로 변환해서 출력 (`tf_listener`)
4. frame 트리를 PDF로 뽑아 좌표계 연결 관계 확인 (`frames_*.pdf`)
5. LiDAR 거리값을 x, y 좌표로 바꾸고, odom 기준으로 변환해서 RViz에 점으로 찍기 (`tf_laser`, `lidar_mapper`)


## 적용된 이론 및 기술
- **TF (Transform)**: 로봇의 여러 부품(몸체, 레이저, IMU 등)마다 있는 좌표계를 서로 바꿔 주는 시스템
  - Parent frame: 기준 좌표계 / Child frame: 부모 기준으로 위치와 회전이 정해지는 좌표계
  - 좌표계 순서: map(절대 좌표) → odom(누적 이동량) → base_footprint(바닥 중심) → base_link(로봇 중심)
- **정적 TF와 동적 TF**
  - 정적: 위치 관계가 안 바뀜(몸체와 센서 등). 처음 한 번만 보내서 네트워크 부담이 적음
  - 동적: 위치가 계속 바뀜(odom과 로봇 등). 실시간으로 계속 보냄
- **Broadcaster와 Listener**: 브로드캐스터는 좌표계 사이 관계를 보내고, 리스너는 받아서 저장해 두었다가 좌표를 계산함
- **거리 → 좌표**: LiDAR는 각도별 거리를 주므로 `x = 거리·cos(각도)`, `y = 거리·sin(각도)`로 좌표를 구함
- **SLAM**: 지도를 만들면서(Mapping) 동시에 내 위치를 찾는 것(Localization)
- **위치 추정 (Localization)**
  - 측정값으로만 추정: IMU, 휠 인코더, LiDAR
  - 확률로 추정: 칼만 필터(위치 1개 예측), 파티클 필터(샘플을 많이 뿌려 확률로 근사)
  - AMCL: 파티클 수와 리샘플링 주기를 상황에 맞게 바꾸는 파티클 필터

## 구현 결과
- 정적 TF로 몸체–레이저–IMU 관계를, 동적 TF로 odom–몸체 관계를 브로드캐스트하도록 구성함.
- 리스너로 한 좌표계의 점이 다른 좌표계에서 어디에 있는지 계산하도록 구성함.
- frame 트리 PDF로 좌표계들이 어떻게 연결되는지 확인함. (`frames_2026-11-29_16.25.08.pdf`)
- LiDAR로 잰 점들을 odom 기준 좌표로 바꿔 RViz에 빨간 점으로 쌓아 지도처럼 보이도록 구성함.

## 제출 파일
- `4_transform/`: TF 실습 패키지
  - `tf_static.py`: 정적 TF 브로드캐스터
  - `tf_dynamic.py`: 동적 TF 브로드캐스터
  - `tf_listener.py`: TF 리스너 (좌표 변환)
  - `tf_laser.py`: LiDAR + TF 좌표 변환
  - `lidar_mapper.py`: LiDAR 점을 RViz 마커로 표시
- `frames_2026-11-29_16.25.08.pdf`: frame 트리
- `1129 수업 필기.txt`: 수업 필기

## 실행 방법
패키지를 워크스페이스의 `src`에 넣고 빌드함. 브로드캐스터를 먼저 켜고, 다른 터미널에서 리스너를 실행함.

```bash
cd ~/robot_navigation/colcon_ws
colcon build --packages-select 4_transform
source install/setup.bash

ros2 run 4_transform tf_static      # 터미널 1
ros2 run 4_transform tf_dynamic     # 터미널 2
ros2 run 4_transform tf_listener    # 터미널 3

ros2 run tf2_tools view_frames      # frame 트리 PDF 만들기
```

- **LiDAR 점 지도**: TurtleBot3 시뮬레이션을 켠 뒤 `ros2 run 4_transform lidar_mapper` 실행. RViz2에서 Fixed Frame을 `odom`으로 맞추고 MarkerArray(`/lidar_points`)를 추가함.

## 필수 의존성
- ROS2, colcon, Python3
- `tf2_ros`, `tf2_geometry_msgs`, `tf2_tools` (TF 브로드캐스트, 변환, frame 트리)
- `visualization_msgs` (RViz 마커)
- TurtleBot3 시뮬레이션, RViz2

## 참고 사항
- 정적 TF는 한 번만 보내도 되고, 동적 TF는 타이머로 계속 보내야 한다.
- 같은 점이라도 어느 좌표계 기준으로 보느냐에 따라 좌표가 달라진다. (레이저 기준으로 보면 음수가 나오기도)
