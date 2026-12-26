#include "teleop_rviz_plugin/teleop_frame.hpp"

#include <string>
#include <utility>

#include <QTabWidget>
#include <QTimer>
#include <QVBoxLayout>

namespace teleop_rviz_plugin
{

TeleopFrame::TeleopFrame(rclcpp::Node::SharedPtr node, QWidget * parent)
: QWidget(parent), node_(std::move(node))
{
  drive_tab_ = new DriveTabWidget(this);
  settings_tab_ = new SettingsTabWidget(this);
  auto * tabs = new QTabWidget(this);
  tabs->addTab(drive_tab_, "Drive");
  tabs->addTab(settings_tab_, "Settings");
  auto * layout = new QVBoxLayout(this);
  layout->addWidget(tabs);

  connect(drive_tab_, &DriveTabWidget::stickMoved, this, [this](const StickPosition & stick) {
    stick_ = stick;
    drive_tab_->setCommand(scale_command(stick_, settings_.limits));
  });
  connect(drive_tab_, &DriveTabWidget::stopClicked, this, &TeleopFrame::stop);
  connect(
    drive_tab_, &DriveTabWidget::limitsStepped, settings_tab_, &SettingsTabWidget::stepLimits);
  connect(settings_tab_, &SettingsTabWidget::settingsChanged, this, &TeleopFrame::applySettings);

  settings_ = settings_tab_->settings();
  drive_tab_->setLimits(settings_.limits);
  updatePublisher();

  auto * publish_timer = new QTimer(this);
  connect(publish_timer, &QTimer::timeout, this, &TeleopFrame::publishCommand);
  publish_timer->start(kPublishPeriod_ms);
}

TeleopFrame::~TeleopFrame()
{
  stop();
}

void TeleopFrame::loadWidget(const rviz_common::Config & config)
{
  settings_tab_->loadWidget(config);
}

void TeleopFrame::saveWidget(rviz_common::Config config) const
{
  settings_tab_->saveWidget(config);
}

void TeleopFrame::stop()
{
  drive_tab_->release();
  // Also when nothing moves here: the user presses Stop because the robot moves.
  stop_messages_left_ = kStopMessages;
  publishCommand();
}

void TeleopFrame::applySettings()
{
  const TeleopSettings previous = settings_;
  settings_ = settings_tab_->settings();
  drive_tab_->setInputMode(settings_.input_mode);
  drive_tab_->setLimits(settings_.limits);
  drive_tab_->setCommand(scale_command(stick_, settings_.limits));
  if (settings_.topic != previous.topic || settings_.message_type != previous.message_type) {
    updatePublisher();
  }
}

void TeleopFrame::updatePublisher()
{
  twist_publisher_.reset();
  twist_stamped_publisher_.reset();
  const std::string topic = settings_.topic.toStdString();
  try {
    if (settings_.message_type == MessageType::kTwist) {
      twist_publisher_ =
        node_->create_publisher<geometry_msgs::msg::Twist>(topic, rclcpp::SystemDefaultsQoS());
    } else {
      twist_stamped_publisher_ = node_->create_publisher<geometry_msgs::msg::TwistStamped>(
        topic, rclcpp::SystemDefaultsQoS());
    }
  } catch (const std::exception & error) {
    // The user can type any text as the topic name.
    RCLCPP_ERROR(node_->get_logger(), "Teleop cannot publish on '%s': %s", topic.c_str(), error.what());
  }
}

bool TeleopFrame::isConnected() const
{
  return (twist_publisher_ && twist_publisher_->get_subscription_count() > 0) ||
         (twist_stamped_publisher_ && twist_stamped_publisher_->get_subscription_count() > 0);
}

void TeleopFrame::publishCommand()
{
  drive_tab_->setConnected(isConnected(), settings_.topic);
  if (!stick_.is_released()) {
    stop_messages_left_ = kStopMessages;
  } else if (stop_messages_left_ > 0) {
    --stop_messages_left_;
  } else {
    return;
  }

  geometry_msgs::msg::TwistStamped message;
  message.header.stamp = node_->now();
  message.header.frame_id = settings_.frame_name.toStdString();
  message.twist = scale_command(stick_, settings_.limits);
  if (twist_publisher_) {
    twist_publisher_->publish(message.twist);
  } else if (twist_stamped_publisher_) {
    twist_stamped_publisher_->publish(message);
  }
}

}  // namespace teleop_rviz_plugin
