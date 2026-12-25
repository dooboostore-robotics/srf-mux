[English](README.md) · 한국어

# srf-mux — 여러 명령 중 하나만 내보내기 (command mux)

**사람 손이 먼저다.** 내비게이션, 리모컨, 임무가 저마다 로봇을 몰려고 한다. 그 가운데 가장 앞선 하나만 통과시킨다. [소개 페이지](https://dooboostore-robotics.github.io/package/srf-mux).

![로봇이 스스로 달리다가 사람이 넘겨받고, 다시 스스로 달린다](docs/images/front/hero.gif)

*청록: 스스로 달린다. 주황: 사람이 몬다. 시뮬레이션.*

| 코드가 아니라 우선순위로 | 알아서 놓아준다 | 로봇 팔에도 |
|---|---|---|
| 입력마다 토픽, 우선순위, timeout이 있다. 설정에서 바꾼다. | 0.5초 동안 명령이 없으면 다음 차례가 다시 몬다. | `joint_state_mux`가 관절 명령에 같은 일을 한다. |

## 해 보기: 넘겨받는다

로봇이 0.2 m/s로 달린다. 사람이 뒤로 당겼다가 손을 뗀다:

```text
0.2 m/s
-0.1 m/s
0.2 m/s
```

```cpp
#include <cstdio>
#include <thread>
#include "srf_mux/nodes/twist_mux_node.hpp"

int main() {
  using srf_engine::msgs::Twist;
  srf_engine::Context context;
  srf_mux::TwistMuxNode mux(context);
  srf_engine::Node robot(context, "robot");
  robot.subscribe<Twist>("cmd_vel_out", [](const Twist& command) {
    std::printf("%.1f m/s\n", command.linear.x);
  });
  const auto send = [&](const char* topic, double speed, int wait_ms) {
    robot.publish(topic, Twist{{speed, 0.0, 0.0}, {}});
    std::this_thread::sleep_for(std::chrono::milliseconds(wait_ms));
  };
  send("cmd_vel_nav", 0.2, 100);     // the robot drives itself
  send("cmd_vel_teleop", -0.1, 100);  // a person takes over
  send("cmd_vel_nav", 0.2, 500);     // not heard: the person was here 0.1 s ago
  send("cmd_vel_nav", 0.2, 100);     // the hand is off for more than 0.5 s
}
```

로봇이 보낸 명령 하나는 출력에 없다. 아직 사람 손이 닿아 있었기 때문이다. [빌드](#빌드)대로 빌드한다.

## 무엇이 들어 있나

> **요약**: 여러 곳(navigation, teleop, 미션 …)이 같은 종류의 명령을 낼 때, mux는 **우선순위가 가장 높고 살아 있는** 것 하나만 내보낸다. 노드는 둘: 속도 명령(`geometry_msgs/Twist`)용 **twist_mux**와 팔 관절 명령(`sensor_msgs/JointState`)용 **joint_state_mux**. ROS 2의 `twist_mux` 패키지와 같은 개념이다.

[srf 패밀리](https://github.com/dooboostore-robotics/srf/blob/main/README_KO.md#srf-패밀리)의 하나로, [srf-engine](https://github.com/dooboostore-robotics/srf-engine) 위에 만든 static 라이브러리 하나, `srf_mux`(CMake target `srf_mux::srf_mux`)다. srf-engine에서 떼어 냈다(예전에는 `srf_engine/nodes/`, namespace `srf_engine::nodes`). 토픽, 노드 이름, 파라미터는 그대로다.

| 헤더 | 내용 |
|---|---|
| `srf_mux/nodes/twist_mux_node.hpp` | `TwistMuxNode` — [문서](docs/twist_mux_KO.md) |
| `srf_mux/nodes/joint_state_mux_node.hpp` | `JointStateMuxNode` — [아래](#joint_state_mux) |
| `srf_mux/nodes/mux_node.hpp` | `MuxNode<Msg>` — 둘이 같이 쓰는 바탕: 입력, lock, timeout, 우선순위 |

## 흐름

```mermaid
flowchart LR
    N["주행<br/>우선순위 10"] -->|cmd_vel_nav| M["twist_mux<br/>보내고 있는<br/>입력 가운데<br/>가장 높은 것"]
    T["손 조작<br/>우선순위 100"] -->|cmd_vel_teleop| M
    L["lock<br/>std_msgs/Bool"] -.->|막는다| M
    M -->|cmd_vel_out| S["velocity_smoother"]
```

짜임과 손 조작이 끼어드는 차례: [architecture](docs/architecture_KO.md).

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

어떤 입력이 이기는지, lock, 파라미터 전부: [docs/twist_mux.md](docs/twist_mux_KO.md).

## joint_state_mux

twist_mux와 같은 방식(`topics`, `locks`, `<입력>.topic` · `.timeout` · `.priority` 파라미터도 같다)이고 메시지만 `sensor_msgs/JointState`다. 출력 토픽은 파라미터 `out_topic`(기본 `arm_joint_command`, forward_command_controller가 듣는 토픽)이고, `enable_out_topic`(기본 `true`)으로 실행 중에 끌 수 있다. 컨트롤러를 바꿔 끼우지 않고 손 조작이 MoveIt을 잠깐 이기고, 손을 떼면 timeout 뒤 MoveIt이 이어 쓴다.

| 기본 입력 | 토픽 | 우선순위 | Timeout (s) |
|---|---|---|---|
| `moveit` | `arm_joint_command_moveit` | 10 | 0.5 |
| `servo` | `arm_joint_command_servo` | 40 | 0.5 |
| `mission` | `arm_joint_command_mission` | 50 | 0.5 |
| `teleop` | `arm_joint_command_teleop` | 100 | 0.5 |

## 라이선스

MIT — [LICENSE](LICENSE) 참고.
