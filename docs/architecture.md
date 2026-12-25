English · [한국어](architecture_KO.md)

# Architecture

> **Summary**: Two nodes, `twist_mux` and `joint_state_mux`, on one base, `MuxNode<Msg>`. The base does all the work; each node only sets its message type, its output parameter and its default inputs. Parameters and topics are in [twist_mux](twist_mux.md).

## Parts

```mermaid
flowchart LR
    I["input topics<br/>one per name in topics"] --> R
    L["lock topics<br/>one per name in locks"] --> K
    subgraph N["MuxNode"]
        R["remember when each<br/>input last arrived"] --> A["pick the winner"]
        K["remember each lock<br/>and when it arrived"] --> A
    end
    A -->|"the message came from the winner"| O["output topic"]
    A -->|"it did not"| X["dropped"]
```

| Part | Code | What it does |
|---|---|---|
| base | `MuxNode<Msg>` | Declares the parameters, subscribes to the inputs and locks |
| input | `on_input` | Notes the time, passes the message on unchanged if its input wins |
| winner | `active` | The live input with the highest priority above every engaged lock |
| lock | `lock_priority` | The highest priority of the engaged locks, -1 when there is none |
| nodes | `TwistMuxNode`, `JointStateMuxNode` | Message type, output parameter (`cmd_vel_out`, `out_topic`), default inputs |

## Threads

The nodes start no thread and no timer for the choice. The callbacks of the inputs and locks run one after another on the node's strand, on the executor of srf-engine, so the members need no lock.

## Flow

Teleop takes over from navigation and gives back:

```mermaid
sequenceDiagram
    participant N as navigation (10)
    participant T as teleop (100)
    participant L as e_stop lock (255)
    participant M as twist_mux
    participant S as velocity_smoother
    N->>M: cmd_vel_nav
    M->>S: cmd_vel_out
    T->>M: cmd_vel_teleop
    M->>S: cmd_vel_out
    N->>M: cmd_vel_nav
    Note over M: dropped: teleop is live
    Note over T: silent for more than its timeout (0.5 s)
    N->>M: cmd_vel_nav
    M->>S: cmd_vel_out
    L->>M: true
    N->>M: cmd_vel_nav
    Note over M: dropped: blocked by the lock<br/>no stop command is sent
    Note over S: stops by its own input_timeout
```

The choice is made only when an input message arrives. When every input goes silent, nothing more is published.

## Messages

This repository defines no message. It uses `geometry_msgs/Twist`, `sensor_msgs/JointState` and `std_msgs/Bool` of [srf-engine](https://github.com/dooboostore-robotics/srf-engine) (`srf_engine/msgs.hpp`), which have the fields of the ROS 2 messages.
