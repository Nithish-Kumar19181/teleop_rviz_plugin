#include <chrono>
#include <memory>
#include <string>
#include <vector>

#include <QApplication>
#include <QComboBox>
#include <QFocusEvent>
#include <QKeyEvent>
#include <QLineEdit>
#include <QMouseEvent>
#include <QPushButton>
#include <geometry_msgs/msg/twist.hpp>
#include <geometry_msgs/msg/twist_stamped.hpp>
#include <gtest/gtest.h>
#include <rclcpp/rclcpp.hpp>
#include <rviz_common/config.hpp>

#include "teleop_rviz_plugin/joystick_widget.hpp"
#include "teleop_rviz_plugin/keyboard_widget.hpp"
#include "teleop_rviz_plugin/settings_tab_widget.hpp"
#include "teleop_rviz_plugin/teleop_command.hpp"
#include "teleop_rviz_plugin/teleop_frame.hpp"

using teleop_rviz_plugin::InputMode;
using teleop_rviz_plugin::JoystickWidget;
using teleop_rviz_plugin::KeyboardWidget;
using teleop_rviz_plugin::MessageType;
using teleop_rviz_plugin::scale_command;
using teleop_rviz_plugin::SettingsTabWidget;
using teleop_rviz_plugin::StickPosition;
using teleop_rviz_plugin::TeleopFrame;
using teleop_rviz_plugin::TeleopLimits;

namespace
{

void send_mouse(QWidget & widget, QEvent::Type type, QPointF position, Qt::KeyboardModifiers modifiers = {})
{
  QMouseEvent event(type, position, Qt::LeftButton, Qt::LeftButton, modifiers);
  QApplication::sendEvent(&widget, &event);
}

void send_key(QWidget & widget, QEvent::Type type, int key, bool is_auto_repeat = false)
{
  QKeyEvent event(type, key, Qt::NoModifier, QString(), is_auto_repeat);
  QApplication::sendEvent(&widget, &event);
}

void send_focus_out(QWidget & widget)
{
  QFocusEvent event(QEvent::FocusOut);
  QApplication::sendEvent(&widget, &event);
}

QPointF top_of(const QWidget & widget)
{
  return {widget.width() / 2.0, 0.0};
}

}  // namespace

TEST(ScaleCommand, UsesTheLimits)
{
  const auto command = scale_command({0.5, -1.0, false}, {0.6, 2.0, 0.0});
  EXPECT_DOUBLE_EQ(command.linear.x, 0.3);
  EXPECT_DOUBLE_EQ(command.linear.y, 0.0);
  EXPECT_DOUBLE_EQ(command.angular.z, -2.0);
}

TEST(ScaleCommand, MovesSidewaysOnlyWhenItIsOn)
{
  const auto sideways = scale_command({0.0, 1.0, true}, {0.6, 2.0, 0.4});
  EXPECT_DOUBLE_EQ(sideways.linear.y, 0.4);
  EXPECT_DOUBLE_EQ(sideways.angular.z, 0.0);

  const auto turn = scale_command({0.0, 1.0, true}, {0.6, 2.0, 0.0});
  EXPECT_DOUBLE_EQ(turn.linear.y, 0.0);
  EXPECT_DOUBLE_EQ(turn.angular.z, 2.0);
}

class JoystickTest : public testing::Test
{
protected:
  void SetUp() override
  {
    joystick_.resize(200, 200);
    QObject::connect(
      &joystick_, &JoystickWidget::stickMoved,
      [this](const StickPosition & stick) { stick_ = stick; });
  }

  JoystickWidget joystick_;
  StickPosition stick_;
};

TEST_F(JoystickTest, FollowsTheMouseUpToTheEdge)
{
  send_mouse(joystick_, QEvent::MouseButtonPress, top_of(joystick_));
  EXPECT_DOUBLE_EQ(stick_.forward, 1.0);
  EXPECT_DOUBLE_EQ(stick_.left, 0.0);
  send_mouse(joystick_, QEvent::MouseMove, {-500.0, 100.0}, Qt::ShiftModifier);
  EXPECT_DOUBLE_EQ(stick_.forward, 0.0);
  EXPECT_DOUBLE_EQ(stick_.left, 1.0);
  EXPECT_TRUE(stick_.is_sideways);
}

TEST_F(JoystickTest, StopsOnReleaseFocusLossAndSpace)
{
  send_mouse(joystick_, QEvent::MouseButtonPress, top_of(joystick_));
  send_mouse(joystick_, QEvent::MouseButtonRelease, top_of(joystick_));
  EXPECT_TRUE(stick_.is_released());

  send_mouse(joystick_, QEvent::MouseButtonPress, top_of(joystick_));
  send_focus_out(joystick_);
  EXPECT_TRUE(stick_.is_released());

  send_mouse(joystick_, QEvent::MouseButtonPress, top_of(joystick_));
  send_key(joystick_, QEvent::KeyPress, Qt::Key_Space);
  // The mouse button is still down, but the robot must stay stopped.
  send_mouse(joystick_, QEvent::MouseMove, top_of(joystick_));
  EXPECT_TRUE(stick_.is_released());
}

class KeyboardTest : public testing::Test
{
protected:
  void SetUp() override
  {
    QObject::connect(
      &keyboard_, &KeyboardWidget::stickMoved,
      [this](const StickPosition & stick) { stick_ = stick; });
  }

  KeyboardWidget keyboard_;
  StickPosition stick_;
};

TEST_F(KeyboardTest, CombinesLettersArrowsAndShift)
{
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_W);
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_Right);
  EXPECT_DOUBLE_EQ(stick_.forward, 1.0);
  EXPECT_DOUBLE_EQ(stick_.left, -1.0);
  EXPECT_FALSE(stick_.is_sideways);
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_Shift);
  EXPECT_TRUE(stick_.is_sideways);
  send_key(keyboard_, QEvent::KeyRelease, Qt::Key_W);
  EXPECT_DOUBLE_EQ(stick_.forward, 0.0);
  EXPECT_DOUBLE_EQ(stick_.left, -1.0);
}

TEST_F(KeyboardTest, StopsOnFocusLossAndSpaceButNotOnAutoRepeat)
{
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_W);
  send_key(keyboard_, QEvent::KeyRelease, Qt::Key_W, true);
  EXPECT_DOUBLE_EQ(stick_.forward, 1.0);
  send_focus_out(keyboard_);
  EXPECT_TRUE(stick_.is_released());

  send_key(keyboard_, QEvent::KeyPress, Qt::Key_W);
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_Space);
  // The keyboard still repeats the held key, but the robot must stay stopped.
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_W, true);
  EXPECT_TRUE(stick_.is_released());
}

TEST_F(KeyboardTest, StepsTheLimitsAlsoOnAutoRepeat)
{
  double speed_m_s = 0.0;
  double yaw_rate_rad_s = 0.0;
  QObject::connect(
    &keyboard_, &KeyboardWidget::limitsStepped,
    [&](double speed_step_m_s, double yaw_rate_step_rad_s) {
      speed_m_s += speed_step_m_s;
      yaw_rate_rad_s += yaw_rate_step_rad_s;
    });
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_E);
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_E, true);
  send_key(keyboard_, QEvent::KeyPress, Qt::Key_Z);
  EXPECT_DOUBLE_EQ(speed_m_s, 0.1);
  EXPECT_DOUBLE_EQ(yaw_rate_rad_s, -0.1);
  // A limit key does not drive.
  EXPECT_TRUE(stick_.is_released());
}

TEST(SettingsTab, StepsStayBetweenZeroAndTheHighestValues)
{
  SettingsTabWidget settings_tab;
  settings_tab.stepLimits(0.05, -0.1);
  EXPECT_NEAR(settings_tab.settings().limits.max_speed_m_s, 0.55, 1e-9);
  EXPECT_NEAR(settings_tab.settings().limits.max_yaw_rate_rad_s, 0.9, 1e-9);

  settings_tab.stepLimits(10.0, -10.0);
  EXPECT_DOUBLE_EQ(settings_tab.settings().limits.max_speed_m_s, 1.0);
  EXPECT_DOUBLE_EQ(settings_tab.settings().limits.max_yaw_rate_rad_s, 0.0);
}

TEST(SettingsTab, LoadsASpeedAboveTheDefaultHighestValue)
{
  rviz_common::Config config;
  config.mapSetValue("Speed Ceiling", 3.0);
  config.mapSetValue("Max Speed", 2.5);
  SettingsTabWidget settings_tab;
  settings_tab.loadWidget(config);
  EXPECT_DOUBLE_EQ(settings_tab.settings().limits.max_speed_m_s, 2.5);
}

TEST(SettingsTab, SavesAndLoads)
{
  rviz_common::Config config;
  config.mapSetValue("Topic", "/robot/cmd_vel");
  config.mapSetValue("Message Type", "TwistStamped");
  config.mapSetValue("Frame Name", "body");
  config.mapSetValue("Input", "Keyboard");
  config.mapSetValue("Max Speed", 0.6);
  config.mapSetValue("Max Yaw Rate", 2.0);
  config.mapSetValue("Max Sideways Speed", 0.3);
  SettingsTabWidget first;
  first.loadWidget(config);
  rviz_common::Config saved;
  first.saveWidget(saved);
  SettingsTabWidget second;
  second.loadWidget(saved);

  const auto settings = second.settings();
  EXPECT_EQ(settings.topic, "/robot/cmd_vel");
  EXPECT_EQ(settings.message_type, MessageType::kTwistStamped);
  EXPECT_EQ(settings.frame_name, "body");
  EXPECT_EQ(settings.input_mode, InputMode::kKeyboard);
  EXPECT_DOUBLE_EQ(settings.limits.max_speed_m_s, 0.6);
  EXPECT_DOUBLE_EQ(settings.limits.max_yaw_rate_rad_s, 2.0);
  EXPECT_DOUBLE_EQ(settings.limits.max_sideways_speed_m_s, 0.3);
}

class TeleopFrameTest : public testing::Test
{
protected:
  void run_for(std::chrono::milliseconds duration)
  {
    const auto end = std::chrono::steady_clock::now() + duration;
    while (std::chrono::steady_clock::now() < end) {
      QApplication::processEvents(QEventLoop::AllEvents, 5);
      rclcpp::spin_some(node_);
    }
  }

  template<typename MessageT>
  auto record(const std::string & topic, std::vector<MessageT> & messages)
  {
    return node_->create_subscription<MessageT>(
      topic, 100, [&messages](const MessageT & message) { messages.push_back(message); });
  }

  rclcpp::Node::SharedPtr node_ = std::make_shared<rclcpp::Node>("teleop_test");
  TeleopFrame frame_{node_};
  JoystickWidget * joystick_ = frame_.findChild<JoystickWidget *>();
};

TEST_F(TeleopFrameTest, SendsTwistWhileHeldThenStopsThenIsQuiet)
{
  std::vector<geometry_msgs::msg::Twist> messages;
  // Not /cmd_vel: a robot or another test can use it at the same time.
  const auto subscription = record("/teleop_test/twist", messages);
  rviz_common::Config config;
  config.mapSetValue("Topic", "/teleop_test/twist");
  frame_.loadWidget(config);
  run_for(std::chrono::milliseconds(500));
  EXPECT_TRUE(messages.empty());

  send_mouse(*joystick_, QEvent::MouseButtonPress, top_of(*joystick_));
  run_for(std::chrono::milliseconds(500));
  ASSERT_GE(messages.size(), 5u);
  EXPECT_DOUBLE_EQ(messages.back().linear.x, TeleopLimits().max_speed_m_s);

  send_mouse(*joystick_, QEvent::MouseButtonRelease, top_of(*joystick_));
  run_for(std::chrono::milliseconds(1000));
  EXPECT_DOUBLE_EQ(messages.back().linear.x, 0.0);
  const auto message_count = messages.size();
  run_for(std::chrono::milliseconds(300));
  EXPECT_EQ(messages.size(), message_count);
}

TEST_F(TeleopFrameTest, ChangesTheSpeedWhileADriveKeyIsHeld)
{
  std::vector<geometry_msgs::msg::Twist> messages;
  const auto subscription = record("/teleop_test/step", messages);
  rviz_common::Config config;
  config.mapSetValue("Topic", "/teleop_test/step");
  config.mapSetValue("Input", "Keyboard");
  frame_.loadWidget(config);
  run_for(std::chrono::milliseconds(500));
  auto * keyboard = frame_.findChild<KeyboardWidget *>();

  send_key(*keyboard, QEvent::KeyPress, Qt::Key_W);
  send_key(*keyboard, QEvent::KeyPress, Qt::Key_E);
  run_for(std::chrono::milliseconds(300));
  ASSERT_FALSE(messages.empty());
  EXPECT_NEAR(messages.back().linear.x, TeleopLimits().max_speed_m_s + 0.05, 1e-9);
}

TEST_F(TeleopFrameTest, SendsTwistStampedWithTheFrameName)
{
  std::vector<geometry_msgs::msg::TwistStamped> messages;
  const auto subscription = record("/teleop_test/twist_stamped", messages);
  rviz_common::Config config;
  config.mapSetValue("Topic", "/teleop_test/twist_stamped");
  config.mapSetValue("Message Type", "TwistStamped");
  config.mapSetValue("Frame Name", "body");
  frame_.loadWidget(config);
  run_for(std::chrono::milliseconds(500));

  send_mouse(*joystick_, QEvent::MouseButtonPress, top_of(*joystick_));
  run_for(std::chrono::milliseconds(300));
  ASSERT_FALSE(messages.empty());
  EXPECT_EQ(messages.back().header.frame_id, "body");
  EXPECT_GT(messages.back().header.stamp.sec, 0);
  EXPECT_DOUBLE_EQ(messages.back().twist.linear.x, TeleopLimits().max_speed_m_s);
}

TEST_F(TeleopFrameTest, SurvivesAnInvalidTopicName)
{
  rviz_common::Config config;
  config.mapSetValue("Topic", "not a topic");
  frame_.loadWidget(config);
  send_mouse(*joystick_, QEvent::MouseButtonPress, top_of(*joystick_));
  run_for(std::chrono::milliseconds(200));
}

int main(int argc, char ** argv)
{
  testing::InitGoogleTest(&argc, argv);
  rclcpp::init(argc, argv);
  QApplication application(argc, argv);
  const int result = RUN_ALL_TESTS();
  rclcpp::shutdown();
  return result;
}
