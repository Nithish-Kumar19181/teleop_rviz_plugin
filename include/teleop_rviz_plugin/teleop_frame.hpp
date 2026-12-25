#pragma once

#include <QWidget>
#include <geometry_msgs/msg/twist.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <rclcpp/rclcpp.hpp>
#include <rviz_common/config.hpp>

#include "teleop_rviz_plugin/drive_tab_widget.hpp"
#include "teleop_rviz_plugin/settings_tab_widget.hpp"
#include "teleop_rviz_plugin/teleop_command.hpp"

namespace teleop_rviz_plugin
{

// The window with the tabs. All of it runs on RViz's own thread, so it needs no locks.
class TeleopFrame : public QWidget
{
  Q_OBJECT

public:
  explicit TeleopFrame(rclcpp::Node::SharedPtr node, QWidget * parent = nullptr);
  ~TeleopFrame() override;

  void loadWidget(const rviz_common::Config & config);
  void saveWidget(rviz_common::Config config) const;
  void stop();

private:
  static constexpr int kPublishPeriod_ms = 50;
  // Sent after the release. Then the topic is free for other publishers.
  static constexpr int kStopMessages = 10;

  void applySettings();
  void updatePublisher();
  void publishCommand();
  bool isConnected() const;

  rclcpp::Node::SharedPtr node_;
  // Only the publisher of the selected message type exists.
  rclcpp::Publisher<geometry_msgs::msg::Twist>::SharedPtr twist_publisher_;
  rclcpp::Publisher<geometry_msgs::msg::TwistStamped>::SharedPtr twist_stamped_publisher_;
  TeleopSettings settings_;
  StickPosition stick_;
  int stop_messages_left_ = 0;

  DriveTabWidget * drive_tab_;
  SettingsTabWidget * settings_tab_;
};

}  // namespace teleop_rviz_plugin
