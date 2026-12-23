#include "srf_mux/nodes/twist_mux_node.hpp"

#include <utility>

namespace srf_mux {

TwistMuxNode::TwistMuxNode(srf_engine::Context& context, std::string name, std::map<std::string, srf_engine::ParamValue> parameters)
    : MuxNode(context, std::move(name), std::move(parameters), "cmd_vel_out", "cmd_vel_out", {"navigation", "teleop"},
          {{"navigation", {"cmd_vel_nav", 0.5, 10}}, {"teleop", {"cmd_vel_teleop", 0.5, 100}}}) {}

}  // namespace srf_mux
