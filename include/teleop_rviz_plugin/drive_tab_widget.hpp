#pragma once

#include <QLabel>
#include <QStackedWidget>
#include <QString>
#include <QWidget>
#include <geometry_msgs/msg/twist.hpp>

#include "teleop_rviz_plugin/joystick_widget.hpp"
#include "teleop_rviz_plugin/keyboard_widget.hpp"
#include "teleop_rviz_plugin/settings_tab_widget.hpp"

namespace teleop_rviz_plugin
{

class DriveTabWidget : public QWidget
{
  Q_OBJECT

public:
  explicit DriveTabWidget(QWidget * parent = nullptr);

  void setInputMode(InputMode input_mode);
  void setCommand(const geometry_msgs::msg::Twist & command);
  void setLimits(const TeleopLimits & limits);
  void setConnected(bool is_connected, const QString & topic);
  void release();

Q_SIGNALS:
  void stickMoved(const teleop_rviz_plugin::StickPosition & stick);
  void stopClicked();
  void limitsStepped(double speed_step_m_s, double yaw_rate_step_rad_s);

private:
  QLabel * connection_label_;
  QStackedWidget * inputs_;
  JoystickWidget * joystick_;
  KeyboardWidget * keyboard_;
  QLabel * speed_label_;
  QLabel * turn_label_;
};

}  // namespace teleop_rviz_plugin
