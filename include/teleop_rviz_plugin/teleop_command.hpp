#pragma once

#include <geometry_msgs/msg/twist.hpp>

namespace teleop_rviz_plugin
{

// Where the user holds the joystick or the keys. Each axis is from -1 to 1.
struct StickPosition
{
  double forward = 0.0;
  double left = 0.0;
  bool is_sideways = false;

  bool is_released() const { return forward == 0.0 && left == 0.0; }
};

struct TeleopLimits
{
  double max_speed_m_s = 0.5;
  double max_yaw_rate_rad_s = 1.0;
  // 0 turns sideways motion off.
  double max_sideways_speed_m_s = 0.0;
};

geometry_msgs::msg::Twist scale_command(const StickPosition & stick, const TeleopLimits & limits);

}  // namespace teleop_rviz_plugin
