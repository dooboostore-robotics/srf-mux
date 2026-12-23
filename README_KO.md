[English](README.md) · 한국어

# srf-mux — 여러 명령 중 하나만 내보내기 (command mux)

> **요약**: 여러 곳(navigation, teleop, 미션 …)이 같은 종류의 명령을 낼 때, mux는 **우선순위가 가장 높고 살아 있는** 것 하나만 내보낸다. Node는 둘: 속도 명령(`geometry_msgs/Twist`)용 **twist_mux**와 팔 관절 명령(`sensor_msgs/JointState`)용 **joint_state_mux**. ROS 2의 `twist_mux` 패키지와 같은 개념이다.

[srf 패밀리](https://github.com/dooboostore-robotics/srf#the-srf-family)의 하나로, [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 위에 만든 static 라이브러리 하나, `srf_mux`(CMake target `srf_mux::srf_mux`)다. srf-engine에서 떼어 냈다(예전에는 `srf_engine/nodes/`, namespace `srf_engine::nodes`). topic, node 이름, 파라미터는 그대로다.

| 헤더 | 내용 |
|---|---|
| `srf_mux/nodes/twist_mux_node.hpp` | `TwistMuxNode` — [문서](docs/twist_mux.md) |
| `srf_mux/nodes/joint_state_mux_node.hpp` | `JointStateMuxNode` — [아래](#joint_state_mux) |
| `srf_mux/nodes/mux_node.hpp` | `MuxNode<Msg>` — 둘이 같이 쓰는 바탕: 입력, lock, timeout, 우선순위 |

## 빌드

srf-engine을 이 repo 옆에 둔다(또는 `-DSRF_ENGINE_DIR=`를 준다. 둘 다 없으면 GitHub에서 한 번 받아 온다):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-mux.git && cd srf-mux
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_mux_tests
```

내 프로젝트에서는 srf-engine 다음에:

```cmake
add_subdirectory(../srf-mux srf_mux)
target_link_libraries(my_robot PRIVATE srf_mux::srf_mux)
```

## 사용법

```cpp
#include "srf_mux/nodes/joint_state_mux_node.hpp"
#include "srf_mux/nodes/twist_mux_node.hpp"

nodes.push_back(std::make_unique<srf_mux::TwistMuxNode>(context));       // cmd_vel_nav (10) · cmd_vel_teleop (100) → cmd_vel_out
nodes.push_back(std::make_unique<srf_mux::JointStateMuxNode>(context));  // 아래 입력들 → arm_joint_command
```

어떤 입력이 이기는지, lock, 파라미터 전부: [docs/twist_mux.md](docs/twist_mux.md).

## joint_state_mux

twist_mux와 같은 방식(`topics`, `locks`, `<입력>.topic` · `.timeout` · `.priority` 파라미터도 같다)이고 메시지만 `sensor_msgs/JointState`다. 출력 topic은 파라미터 `out_topic`(기본 `arm_joint_command`, forward_command_controller가 듣는 topic)이다. 컨트롤러를 바꿔 끼우지 않고 손 조작이 MoveIt을 잠깐 이기고, 손을 떼면 timeout 뒤 MoveIt이 이어 쓴다.

| 기본 입력 | Topic | 우선순위 | Timeout (s) |
|---|---|---|---|
| `moveit` | `arm_joint_command_moveit` | 10 | 0.5 |
| `servo` | `arm_joint_command_servo` | 40 | 0.5 |
| `mission` | `arm_joint_command_mission` | 50 | 0.5 |
| `teleop` | `arm_joint_command_teleop` | 100 | 0.5 |

## 라이선스

MIT — [LICENSE](LICENSE) 참고.
