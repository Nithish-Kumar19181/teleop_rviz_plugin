#include "teleop_rviz_plugin/teleop_command.hpp"

namespace teleop_rviz_plugin
{

geometry_msgs::msg::Twist scale_command(const StickPosition & stick, const TeleopLimits & limits)
{
  geometry_msgs::msg::Twist command;
  command.linear.x = stick.forward * limits.max_speed_m_s;
  if (stick.is_sideways && limits.max_sideways_speed_m_s > 0.0) {
    command.linear.y = stick.left * limits.max_sideways_speed_m_s;
  } else {
    command.angular.z = stick.left * limits.max_yaw_rate_rad_s;
  }
  return command;
}

}  // namespace teleop_rviz_plugin
