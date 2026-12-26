#include "teleop_rviz_plugin/drive_tab_widget.hpp"

#include <QGroupBox>
#include <QHBoxLayout>
#include <QPushButton>
#include <QVBoxLayout>

namespace teleop_rviz_plugin
{

DriveTabWidget::DriveTabWidget(QWidget * parent) : QWidget(parent)
{
  connection_label_ = new QLabel(this);
  connection_label_->setWordWrap(true);

  joystick_ = new JoystickWidget(this);
  keyboard_ = new KeyboardWidget(this);
  inputs_ = new QStackedWidget(this);
  inputs_->addWidget(joystick_);
  inputs_->addWidget(keyboard_);
  connect(joystick_, &JoystickWidget::stickMoved, this, &DriveTabWidget::stickMoved);
  connect(keyboard_, &KeyboardWidget::stickMoved, this, &DriveTabWidget::stickMoved);
  connect(keyboard_, &KeyboardWidget::limitsStepped, this, &DriveTabWidget::limitsStepped);

  speed_label_ = new QLabel(this);
  turn_label_ = new QLabel(this);
  auto * readout_layout = new QHBoxLayout();
  for (QLabel * label : {speed_label_, turn_label_}) {
    label->setAlignment(Qt::AlignCenter);
    readout_layout->addWidget(label);
  }
  setCommand(geometry_msgs::msg::Twist());

  auto * drive_group = new QGroupBox("Drive", this);
  auto * drive_layout = new QVBoxLayout(drive_group);
  drive_layout->addWidget(inputs_, 1);
  drive_layout->addLayout(readout_layout);

  auto * stop_button = new QPushButton("Stop", this);
  stop_button->setMinimumHeight(40);
  stop_button->setStyleSheet("background-color: #c62828; color: white; font-weight: bold;");
  connect(stop_button, &QPushButton::clicked, this, &DriveTabWidget::stopClicked);

  auto * layout = new QVBoxLayout(this);
  layout->addWidget(connection_label_);
  layout->addWidget(drive_group, 1);
  layout->addWidget(stop_button);
}

void DriveTabWidget::setInputMode(InputMode input_mode)
{
  inputs_->setCurrentIndex(static_cast<int>(input_mode));
}

void DriveTabWidget::setCommand(const geometry_msgs::msg::Twist & command)
{
  speed_label_->setText(QString("Speed %1 m/s").arg(command.linear.x, 0, 'f', 2));
  turn_label_->setText(
    command.linear.y == 0.0 ? QString("Yaw %1 rad/s").arg(command.angular.z, 0, 'f', 2) :
                              QString("Sideways %1 m/s").arg(command.linear.y, 0, 'f', 2));
}

void DriveTabWidget::setLimits(const TeleopLimits & limits)
{
  keyboard_->setLimits(limits);
}

void DriveTabWidget::setConnected(bool is_connected, const QString & topic)
{
  connection_label_->setText(
    is_connected ? QString("● Connected to %1").arg(topic) :
                   QString("○ No robot listens on %1 for this message type").arg(topic));
  connection_label_->setStyleSheet(is_connected ? "color: #2e7d32;" : "color: #c62828;");
}

void DriveTabWidget::release()
{
  joystick_->release();
  keyboard_->release();
}

}  // namespace teleop_rviz_plugin
