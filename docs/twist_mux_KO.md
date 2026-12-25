[English](twist_mux.md) · 한국어

# twist_mux — 여러 속도 명령 가운데 하나 고르기

> **요약**: 여러 곳(내비게이션, teleop, 스크립트 …)에서 오는 속도 명령 가운데 **살아 있고 우선순위가 가장 높은** 것만 `cmd_vel_out`으로 보낸다. `lock` 토픽(`std_msgs/Bool`)으로 정해진 우선순위 이하를 모두 막을 수 있다. ROS `twist_mux`와 같은 개념이다.

## 언제 쓰나

- 내비게이션이 로봇을 모는 중에 사람이 조이스틱이나 키보드로 **끼어들면** 사람이 이기게 하고 싶을 때.
- 비상 정지 버튼처럼 "이 신호가 켜져 있는 동안 아래 명령은 모두 막는다"가 필요할 때.

## 흐름도

```mermaid
flowchart LR
    N["cmd_vel_nav<br/>(내비게이션, 우선순위 10)"] --> M[twist_mux]
    T["cmd_vel_teleop<br/>(teleop, 우선순위 100)"] --> M
    L["lock 토픽<br/>(std_msgs/Bool)"] -. 막기 .-> M
    M -- "cmd_vel_out<br/>(이긴 입력 그대로)" --> S[velocity_smoother]
```

```mermaid
flowchart TD
    A[입력 X에 Twist가 왔다] --> B[X의 마지막 받은 시각을 고친다]
    B --> C[살아 있는 입력을 고른다]
    C --> D{"X가 이겼나?<br/>(timeout 안 · lock보다 위 · 우선순위가 가장 높음)"}
    D -- 예 --> P[cmd_vel_out에 그대로 낸다]
    D -- 아니오 --> Q[버린다]
```

## 동작

1. **입력 목록**: `topics` 파라미터는 **입력 이름의 목록**이다(토픽 이름이 아니다). 생성자가 이름마다 `<name>.topic`, `<name>.timeout`, `<name>.priority` 파라미터를 선언한다.
   - `navigation`의 기본값은 `cmd_vel_nav` / 0.5 s / 우선순위 10
   - `teleop`의 기본값은 `cmd_vel_teleop` / 0.5 s / 우선순위 100
   - 다른 이름이면 이름 자체가 기본 토픽 / 0.5 s / 우선순위 50
2. **고르기**: 한 번이라도 받았고 마지막 메시지가 `timeout`초 안에 왔으면 살아 있는 입력이다. 살아 있는 입력 가운데 우선순위가 가장 높은 것이 이긴다. 같으면 알파벳으로 뒤에 오는 이름이 이긴다.
3. **언제 내나**: 이긴 입력의 메시지가 올 **때마다** 그 메시지를 그대로 `cmd_vel_out`에 다시 낸다. 타이머는 없다.
4. **lock**: `locks`의 이름마다 `<name>.topic`(기본: 그 이름), `<name>.timeout`(기본 0), `<name>.priority`(기본 255)가 생긴다. 다음 가운데 하나면 lock이 **걸린다**:
   - 마지막으로 받은 값이 `true`
   - `timeout > 0`인데 `timeout`초 동안 메시지가 없다 (살아 있다는 신호가 끊김 → 안전하게 막는다. 시작한 때부터 잰다)
   우선순위가 걸린 lock의 우선순위 **이하**인 입력은 모두 막힌다.

## 인터페이스

### 토픽

| 방향 | 이름 | 타입 | QoS | 설명 |
|---|---|---|---|---|
| 입력 | `<input>.topic`의 값 (기본 `cmd_vel_nav`, `cmd_vel_teleop`) | `geometry_msgs/Twist` | `QOS_COMMAND` | 속도 명령 |
| 입력 | `<lock>.topic`의 값 | `std_msgs/Bool` | `QOS_COMMAND` | `true`면 막는다 |
| 출력 | `cmd_vel_out` 파라미터의 값 (기본 `cmd_vel_out`) | `geometry_msgs/Twist` | `QOS_DEFAULT` | 이긴 명령 |

### 파라미터

| 이름 | 타입 | 기본값 | 검사 | 설명 |
|---|---|---|---|---|
| `cmd_vel_out` | string | `"cmd_vel_out"` | | 출력 토픽. 비우면 출력하지 않는다 |
| `enable_cmd_vel_out` | bool | `true` | | `false`: 아무것도 내지 않는다. 마지막 명령이 0이 아니었으면 0 명령을 한 번 먼저 보낸다 |
| `topics` | string[] | `["navigation", "teleop"]` | 읽기 전용 | 입력 이름 목록 |
| `locks` | string[] | `[]` | 읽기 전용 | lock 이름 목록 |
| `<input>.topic` | string | 위 참고 | 읽기 전용 | 입력 토픽 |
| `<input>.timeout` | double | `0.5` | > 0 | 입력을 살아 있는 것으로 보는 시간(s) |
| `<input>.priority` | int | 10 / 100 / 50 | 0~255 | 높은 쪽이 이긴다 |
| `<lock>.topic` | string | lock 이름 | 읽기 전용 | lock 토픽 |
| `<lock>.timeout` | double | `0.0` | ≥ 0 | 0이면 시간 검사를 하지 않는다 |
| `<lock>.priority` | int | `255` | 0~255 | 이 값 이하인 입력을 막는다 |

> `topics`, `locks`와 모든 `.topic`은 읽기 전용이다: 만들 때 정해지고 구독도 그때 고정된다. `timeout`과 `priority`는 실행 중에 바꿀 수 있고 다음 메시지부터 듣는다. `cmd_vel_out`도 실행 중에 바꿀 수 있다.

## 예

```cpp
#include "srf_mux/nodes/twist_mux_node.hpp"

nodes.push_back(std::make_unique<srf_mux::TwistMuxNode>(
    context, "twist_mux",
    std::map<std::string, srf_engine::ParamValue>{
        {"cmd_vel_out", std::string("cmd_vel_mux")},
        {"topics", std::vector<std::string>{"navigation", "teleop", "script"}},
        {"script.topic", std::string("cmd_vel_script")},
        {"script.priority", 50},
        {"locks", std::vector<std::string>{"estop"}},
        {"estop.topic", std::string("e_stop")},
        {"estop.priority", 255},   // blocks everything when engaged
    }));
```

지금 이기고 있는 입력 이름은 `mux.active()`로, 걸린 lock의 가장 높은 우선순위는 `mux.lock_priority()`로 안다(없으면 -1).

## ROS 2와 다른 점

- ROS `twist_mux`처럼 모든 입력이 끊기면 아무것도 내지 않는다. SRF에서는 다음 단계인 [velocity_smoother](https://github.com/dooboostore-robotics/srf-nav/blob/main/docs/velocity_smoother_KO.md)가 `input_timeout` 뒤에 속도를 0까지 줄인다.
- 입력에 대한 진단(어느 것이 이기는지, 어느 것이 끊겼는지)은 없다. 모든 srf 노드가 `diagnostics`에 내는 것만 있다. `TwistStamped` 입력도 없다.
- 설정은 YAML이 아니라 노드 파라미터(`<name>.topic` 등)로 준다.

## 주의할 점과 한계

- 모든 입력이 timeout되어도 **멈춤 명령을 내지 않는다**. 혼자 쓰면 마지막 명령을 받은 하드웨어가 계속 움직일 수 있으니, 뒤에 velocity_smoother나 하드웨어 쪽 명령 제한 시간을 둔다.
- lock이 걸릴 때도 멈춤 명령을 내지 않는다(막힌 입력의 메시지를 그냥 버린다).

## 관련 문서

- [구조](architecture_KO.md) — 부품, 그리고 조종을 넘겨받는 과정 처음부터 끝까지
- [velocity_smoother](https://github.com/dooboostore-robotics/srf-nav/blob/main/docs/velocity_smoother_KO.md) → [collision_monitor](https://github.com/dooboostore-robotics/srf-nav/blob/main/docs/collision_monitor_KO.md) — 보통 이 차례로 잇는다
- [navigator](https://github.com/dooboostore-robotics/srf-nav/blob/main/docs/navigator_KO.md) · [nav2](https://github.com/dooboostore-robotics/srf-nav/blob/main/docs/nav2/README_KO.md)

## 소스 위치

- [`include/srf_mux/nodes/twist_mux_node.hpp`](../include/srf_mux/nodes/twist_mux_node.hpp)
- [`src/nodes/twist_mux_node.cpp`](../src/nodes/twist_mux_node.cpp)
