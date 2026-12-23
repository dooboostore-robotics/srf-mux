#include <cmath>
#include <memory>
#include <string>
#include <vector>

#include "srf_engine/context.hpp"
#include "srf_engine/msgs.hpp"
#include "srf_engine/node.hpp"
#include "srf_engine/time/time.hpp"
#include "srf_mux/nodes/joint_state_mux_node.hpp"
#include "srf_mux/nodes/twist_mux_node.hpp"
#include "test_framework.hpp"

SRF_TEST(twist_mux_priority_timeout_and_forwarding) {
  srf_engine::Context::Options options;
  options.time_source = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context context(options);
  srf_mux::TwistMuxNode mux(context, "mux",
                             {{"topics", std::vector<std::string>{"teleop"}},
                              {"cmd_vel_out", std::string("cmd_vel")}});
  srf_engine::msgs::Twist received;
  bool got = false;
  srf_engine::Node monitor(context, "mux_monitor");
  monitor.subscribe<srf_engine::msgs::Twist>("cmd_vel", [&](const srf_engine::msgs::Twist& twist) {
    received = twist;
    got = true;
  });
  monitor.publish("cmd_vel_teleop", srf_engine::msgs::Twist{{0.2, 0.0, 0.0}, {0.0, 0.0, 0.5}});
  CHECK(got);
  CHECK_NEAR(0.2, received.linear.x, 1e-12);
  CHECK_NEAR(0.5, received.angular.z, 1e-12);
}

SRF_TEST(joint_state_mux_priority) {
  srf_engine::Context::Options options;
  options.time_source = std::make_shared<srf_engine::SimulatedTimeSource>();
  srf_engine::Context context(options);
  srf_mux::JointStateMuxNode mux(context, "joint_state_mux");
  std::vector<double> received;
  srf_engine::Node monitor(context, "joint_mux_monitor");
  monitor.subscribe<srf_engine::msgs::JointState>("arm_joint_command", [&](const srf_engine::msgs::JointState& m) { received = m.position; });
  srf_engine::msgs::JointState moveit, teleop;
  moveit.position = {0.1};
  teleop.position = {0.9};
  monitor.publish("arm_joint_command_moveit", moveit);
  CHECK(received.size() == 1 && std::abs(received[0] - 0.1) < 1e-12);
  monitor.publish("arm_joint_command_teleop", teleop);  // 손 조작 (100) 이 MoveIt (10) 을 이긴다
  CHECK(std::abs(received[0] - 0.9) < 1e-12);
  monitor.publish("arm_joint_command_moveit", moveit);  // 손 조작이 살아 있는 동안 MoveIt 은 막힌다
  CHECK(std::abs(received[0] - 0.9) < 1e-12);
  CHECK_EQ(std::string("teleop"), mux.active());
}
