#include "RerunBridge/RerunBridge.hpp"

#include <cstdint>

namespace rerun_bridge
{

// ════════════════════════════════════════════════════════════════════════════
// Helper macro — log a single scalar value with the correct Rerun API.
// rerun::Scalars requires an explicit rerun::components::Scalar{} to avoid
// ambiguity between its Collection constructor and the copy/move constructors.
// ════════════════════════════════════════════════════════════════════════════
#define RR_SCALAR(val) rerun::Scalars(rerun::components::Scalar{static_cast<double>(val)})

// ════════════════════════════════════════════════════════════════════════════
// Constructor
// ════════════════════════════════════════════════════════════════════════════

RerunBridge::RerunBridge(const rclcpp::NodeOptions & options)
: Node("rerun_bridge", options)
{
  // ── Declare & read parameters ─────────────────────────────────────────────
  sensors_topic_     = declare_parameter<std::string>("plc_topic",         "/controllino/sensors");
  connect_to_viewer_ = declare_parameter<bool>       ("connect_to_viewer", true);
  rrd_output_path_   = declare_parameter<std::string>("rrd_output_path",   "");

  // ── Initialise Rerun stream ───────────────────────────────────────────────
  if (connect_to_viewer_) {
    const rerun::Error err = rec_.connect_grpc();
    if (!err.is_ok()) {
      // rerun::Error carries the message in the .description string member.
      RCLCPP_WARN(get_logger(), "Rerun: could not connect to viewer: %s",
        err.description.c_str());
    } else {
      RCLCPP_INFO(get_logger(), "Rerun: streaming to viewer");
    }
  }

  if (!rrd_output_path_.empty()) {
    const rerun::Error err = rec_.save(rrd_output_path_);
    if (!err.is_ok()) {
      RCLCPP_WARN(get_logger(), "Rerun: could not open output file '%s': %s",
        rrd_output_path_.c_str(), err.description.c_str());
    } else {
      RCLCPP_INFO(get_logger(), "Rerun: saving recording to '%s'",
        rrd_output_path_.c_str());
    }
  }

  // ── Subscriptions ─────────────────────────────────────────────────────────
  sensors_sub_ = create_subscription<uls_eps_msgs::msg::Sensors>(
    sensors_topic_, rclcpp::SensorDataQoS(),
    [this](const uls_eps_msgs::msg::Sensors::SharedPtr msg) {
      sensors_callback(msg);
    });

  RCLCPP_INFO(get_logger(), "EPS bridge started. Subscribed to '%s'",
    sensors_topic_.c_str());
}

// ════════════════════════════════════════════════════════════════════════════
// Helpers
// ════════════════════════════════════════════════════════════════════════════

void RerunBridge::set_ros_time(const builtin_interfaces::msg::Time & stamp)
{
  const std::int64_t ns =
    static_cast<std::int64_t>(stamp.sec) * 1'000'000'000LL +
    static_cast<std::int64_t>(stamp.nanosec);

  rec_.set_time_timestamp_nanos_since_epoch("ros_time", ns);
}

// ════════════════════════════════════════════════════════════════════════════
// Sensors callback
// ════════════════════════════════════════════════════════════════════════════

void RerunBridge::sensors_callback(const uls_eps_msgs::msg::Sensors::SharedPtr msg)
{
  // ── 1. Anchor everything to the message's own timestamp ──────────────────
  set_ros_time(msg->stamp);

  // ── 2. Bus voltage ────────────────────────────────────────────────────────
  rec_.log("eps/bus_voltage", RR_SCALAR(msg->bus_voltage));

  // ── 3. Current sensors ────────────────────────────────────────────────────
  for (const auto & cs : msg->current_sensors) {
    const std::string base = "eps/current_sensor/" + std::to_string(cs.sens_id);

    rec_.log(base + "/current_mA",   RR_SCALAR(cs.current));
    rec_.log(base + "/consumed_mAh", RR_SCALAR(cs.ce));
    rec_.log(base + "/ocd_flag",     RR_SCALAR(cs.ocd_flags         ? 1.0 : 0.0));
    rec_.log(base + "/current_ovf",  RR_SCALAR(cs.current_ovf_flags ? 1.0 : 0.0));
    rec_.log(base + "/charge_ovf",   RR_SCALAR(cs.charge_ovf_flags  ? 1.0 : 0.0));
  }

  // ── 4. Shunt sensors ──────────────────────────────────────────────────────
  for (std::size_t i = 0; i < msg->shunt_sensors.size(); ++i) {
    const auto & ss = msg->shunt_sensors[i];
    const std::string base = "eps/shunt_sensor/" + std::to_string(i);

    rec_.log(base + "/voltage_mV",   RR_SCALAR(ss.voltage));
    rec_.log(base + "/current_mA",   RR_SCALAR(ss.current));
    rec_.log(base + "/power_W",      RR_SCALAR(ss.power));
    rec_.log(base + "/consumed_mAh", RR_SCALAR(ss.ce));
    rec_.log(base + "/soc_pct",      RR_SCALAR(static_cast<double>(ss.soc) / 10.0));
  }
}

}  // namespace rerun_bridge