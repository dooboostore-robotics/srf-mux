[English](architecture.md) · 한국어

# 구조

> **요약**: 노드 둘, `twist_mux`와 `joint_state_mux`가 바탕 하나 `MuxNode<Msg>` 위에 있다. 일은 모두 바탕이 하고, 각 노드는 메시지 타입, 출력 파라미터, 기본 입력만 정한다. 파라미터와 토픽은 [twist_mux](twist_mux_KO.md)에 있다.

## 부품

```mermaid
flowchart LR
    I["입력 토픽<br/>topics의 이름마다 하나"] --> R
    L["lock 토픽<br/>locks의 이름마다 하나"] --> K
    subgraph N["MuxNode"]
        R["입력마다 마지막으로<br/>온 때를 적어 둔다"] --> A["이긴 입력을 고른다"]
        K["lock마다 값과<br/>온 때를 적어 둔다"] --> A
    end
    A -->|"이긴 입력에서 온 메시지"| O["출력 토픽"]
    A -->|"아닌 메시지"| X["버린다"]
```

| 부품 | 코드 | 하는 일 |
|---|---|---|
| 바탕 | `MuxNode<Msg>` | 파라미터를 선언하고 입력과 lock을 구독한다 |
| 입력 | `on_input` | 시각을 적고, 그 입력이 이겼으면 메시지를 그대로 넘긴다 |
| 이긴 입력 | `active` | 살아 있는 입력 가운데, 걸린 lock보다 모두 위에 있고 우선순위가 가장 높은 것 |
| lock | `lock_priority` | 걸린 lock의 우선순위 가운데 가장 높은 것, 없으면 -1 |
| 노드 | `TwistMuxNode`, `JointStateMuxNode` | 메시지 타입, 출력 파라미터(`cmd_vel_out`, `out_topic`), 기본 입력 |

## 스레드

고르는 일을 위해 따로 띄우는 스레드도 타이머도 없다. 입력과 lock의 콜백은 srf-engine의 executor 위, 노드의 strand에서 하나씩 차례로 돈다. 그래서 멤버 변수에 자물쇠가 필요 없다.

## 흐름

사람이 조종을 넘겨받았다가 돌려주는 과정:

```mermaid
sequenceDiagram
    participant N as 내비게이션 (10)
    participant T as teleop (100)
    participant L as e_stop lock (255)
    participant M as twist_mux
    participant S as velocity_smoother
    N->>M: cmd_vel_nav
    M->>S: cmd_vel_out
    T->>M: cmd_vel_teleop
    M->>S: cmd_vel_out
    N->>M: cmd_vel_nav
    Note over M: 버림: teleop이 살아 있다
    Note over T: 자기 timeout (0.5 s) 넘게 조용하다
    N->>M: cmd_vel_nav
    M->>S: cmd_vel_out
    L->>M: true
    N->>M: cmd_vel_nav
    Note over M: 버림: lock이 막았다<br/>멈춤 명령은 보내지 않는다
    Note over S: 자기 input_timeout으로 멈춘다
```

고르는 일은 입력 메시지가 올 때만 한다. 모든 입력이 조용해지면 아무것도 내지 않는다.

## 메시지

이 저장소는 메시지를 새로 정의하지 않는다. [srf-engine](https://github.com/dooboostore-robotics/srf-engine)(`srf_engine/msgs.hpp`)의 `geometry_msgs/Twist`, `sensor_msgs/JointState`, `std_msgs/Bool`을 쓰며, 필드는 ROS 2 메시지와 같다.
