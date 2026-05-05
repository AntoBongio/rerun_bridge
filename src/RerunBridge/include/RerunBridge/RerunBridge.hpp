/*
Copyright 2026 Thales Alenia Space
*/

#ifndef RERUNBRIDGE__RERUNBRIDGE_HPP_
#define RERUNBRIDGE__RERUNBRIDGE_HPP_

#include <rclcpp/rclcpp.hpp>
#include <rerun.hpp>

#include <uls_eps_msgs/msg/sensors.hpp>

namespace rerun_bridge
{

class RerunBridge : public rclcpp::Node
{
public:
  explicit RerunBridge(const rclcpp::NodeOptions & options = rclcpp::NodeOptions{});

private:
  // ── Rerun recording stream ──────────────────────────────────────────────────
  // StoreKind::Recording is now the default; no second argument needed.
  rerun::RecordingStream rec_{"rerun_bridge"};

  // ── Subscriptions ───────────────────────────────────────────────────────────
  rclcpp::Subscription<uls_eps_msgs::msg::Sensors>::SharedPtr sensors_sub_;

  // ── Parameters ──────────────────────────────────────────────────────────────
  std::string sensors_topic_;
  bool        connect_to_viewer_;
  std::string rrd_output_path_;

  // ── Helpers ─────────────────────────────────────────────────────────────────
  void sensors_callback(const uls_eps_msgs::msg::Sensors::SharedPtr msg);

  /// Push the ROS header stamp onto the "ros_time" Rerun timeline.
  void set_ros_time(const builtin_interfaces::msg::Time & stamp);
};

}  // namespace rerun_bridge

#endif  // RERUNBRIDGE__RERUNBRIDGE_HPP_