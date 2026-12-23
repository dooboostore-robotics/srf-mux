English · [한국어](README_KO.md)

# srf-mux — one command out of several (command muxes)

> **Summary**: Several sources (navigation, teleop, a mission, …) publish the same kind of command; a mux passes on only the **highest-priority live** one. Two nodes: **twist_mux** for velocity commands (`geometry_msgs/Twist`) and **joint_state_mux** for arm joint commands (`sensor_msgs/JointState`). Same concept as ROS 2's `twist_mux` package.

Part of the [srf family](https://github.com/dooboostore-robotics/srf#the-srf-family): one static library, `srf_mux` (CMake target `srf_mux::srf_mux`), built on [srf-engine](https://github.com/dooboostore-robotics/srf-engine). Moved out of srf-engine (was `srf_engine/nodes/`, namespace `srf_engine::nodes`). Topics, node names and parameters are unchanged.

| Header | Contents |
|---|---|
| `srf_mux/nodes/twist_mux_node.hpp` | `TwistMuxNode` — [docs](docs/twist_mux.md) |
| `srf_mux/nodes/joint_state_mux_node.hpp` | `JointStateMuxNode` — [below](#joint_state_mux) |
| `srf_mux/nodes/mux_node.hpp` | `MuxNode<Msg>` — the base both share: inputs, locks, timeouts, priorities |

## Build

Put srf-engine next to this repo (or pass `-DSRF_ENGINE_DIR=`; without either it is fetched from GitHub once):

```bash
git clone https://github.com/dooboostore-robotics/srf-engine.git
git clone https://github.com/dooboostore-robotics/srf-mux.git && cd srf-mux
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build -j 4
ctest --test-dir build --output-on-failure      # srf_mux_tests
```

In your project, after srf-engine:

```cmake
add_subdirectory(../srf-mux srf_mux)
target_link_libraries(my_robot PRIVATE srf_mux::srf_mux)
```

## Usage

```cpp
#include "srf_mux/nodes/joint_state_mux_node.hpp"
#include "srf_mux/nodes/twist_mux_node.hpp"

nodes.push_back(std::make_unique<srf_mux::TwistMuxNode>(context));       // cmd_vel_nav (10) · cmd_vel_teleop (100) → cmd_vel_out
nodes.push_back(std::make_unique<srf_mux::JointStateMuxNode>(context));  // the inputs below → arm_joint_command
```

How an input wins, locks, and every parameter: [docs/twist_mux.md](docs/twist_mux.md).

## joint_state_mux

Works like twist_mux (same `topics`, `locks`, `<input>.topic` · `.timeout` · `.priority` parameters) with `sensor_msgs/JointState` messages. The output topic is the parameter `out_topic` (default `arm_joint_command`, the topic a forward_command_controller listens to). A person can override MoveIt for a moment without switching controllers; when the hand is off, MoveIt takes over again after the timeout.

| Default input | Topic | Priority | Timeout (s) |
|---|---|---|---|
| `moveit` | `arm_joint_command_moveit` | 10 | 0.5 |
| `servo` | `arm_joint_command_servo` | 40 | 0.5 |
| `mission` | `arm_joint_command_mission` | 50 | 0.5 |
| `teleop` | `arm_joint_command_teleop` | 100 | 0.5 |

## License

MIT — see [LICENSE](LICENSE).
