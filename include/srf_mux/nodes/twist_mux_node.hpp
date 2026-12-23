#pragma once

#include <map>
#include <string>

#include "srf_mux/nodes/mux_node.hpp"

namespace srf_mux {

// ROS twist_mux 흉내: 여러 속도 명령 중 우선순위가 가장 높고 살아 있는(timeout 안에 받은) 것 하나만
// cmd_vel_out으로 낸다. lock(std_msgs/Bool)이 켜져 있으면 그 priority 이하 입력은 막힌다.
class TwistMuxNode final : public MuxNode<srf_engine::msgs::Twist> {
 public:
  explicit TwistMuxNode(srf_engine::Context& context, std::string name = "twist_mux", std::map<std::string, srf_engine::ParamValue> parameters = {});

  [[nodiscard]] std::string cmd_vel_out() const { return out_topic(); }
};

}  // namespace srf_mux
