#pragma once

#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFormLayout>
#include <QLineEdit>
#include <QString>
#include <QWidget>
#include <rviz_common/config.hpp>

#include "teleop_rviz_plugin/teleop_command.hpp"

namespace teleop_rviz_plugin
{

// The order is the order of the entries in the combo boxes.
enum class MessageType { kTwist, kTwistStamped };
enum class InputMode { kJoystick, kKeyboard };

struct TeleopSettings
{
  QString topic;
  MessageType message_type;
  QString frame_name;
  InputMode input_mode;
  TeleopLimits limits;
};

class SettingsTabWidget : public QWidget
{
  Q_OBJECT

public:
  explicit SettingsTabWidget(QWidget * parent = nullptr);

  TeleopSettings settings() const;
  // Changes the speed and the yaw rate, from 0 up to their highest values.
  void stepLimits(double speed_step_m_s, double yaw_rate_step_rad_s);
  void loadWidget(const rviz_common::Config & config);
  void saveWidget(rviz_common::Config config) const;

Q_SIGNALS:
  void settingsChanged();

private:
  QDoubleSpinBox * addLimit(QFormLayout * form, const QString & label, double value);
  void updateFrameNameVisibility();

  QFormLayout * command_form_;
  QLineEdit * topic_edit_;
  QComboBox * message_type_box_;
  QLineEdit * frame_name_edit_;
  QComboBox * input_mode_box_;
  QDoubleSpinBox * speed_box_;
  QDoubleSpinBox * yaw_rate_box_;
  QDoubleSpinBox * sideways_speed_box_;
  QDoubleSpinBox * speed_ceiling_box_;
  QDoubleSpinBox * yaw_rate_ceiling_box_;
};

}  // namespace teleop_rviz_plugin
