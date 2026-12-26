#include "teleop_rviz_plugin/settings_tab_widget.hpp"

#include <QGroupBox>
#include <QSignalBlocker>
#include <QVBoxLayout>

namespace teleop_rviz_plugin
{

SettingsTabWidget::SettingsTabWidget(QWidget * parent) : QWidget(parent)
{
  topic_edit_ = new QLineEdit("/cmd_vel", this);
  message_type_box_ = new QComboBox(this);
  message_type_box_->addItems({"Twist", "TwistStamped"});
  frame_name_edit_ = new QLineEdit("base_link", this);
  input_mode_box_ = new QComboBox(this);
  input_mode_box_->addItems({"Joystick", "Keyboard"});

  auto * command_group = new QGroupBox("Command", this);
  command_form_ = new QFormLayout(command_group);
  command_form_->addRow("Topic", topic_edit_);
  command_form_->addRow("Message type", message_type_box_);
  command_form_->addRow("Frame name", frame_name_edit_);
  command_form_->addRow("Input", input_mode_box_);

  auto * limits_group = new QGroupBox("Limits", this);
  auto * limits_form = new QFormLayout(limits_group);
  const TeleopLimits defaults;
  speed_box_ = addLimit(limits_form, "Speed (m/s)", defaults.max_speed_m_s);
  yaw_rate_box_ = addLimit(limits_form, "Yaw rate (rad/s)", defaults.max_yaw_rate_rad_s);
  sideways_speed_box_ =
    addLimit(limits_form, "Sideways speed (m/s)", defaults.max_sideways_speed_m_s);
  sideways_speed_box_->setSpecialValueText("Off");
  speed_ceiling_box_ = addLimit(limits_form, "Highest speed (m/s)", 1.0);
  yaw_rate_ceiling_box_ = addLimit(limits_form, "Highest yaw rate (rad/s)", 2.0);
  const auto keep_below = [](QDoubleSpinBox * value_box, QDoubleSpinBox * ceiling_box) {
      value_box->setMaximum(ceiling_box->value());
      connect(
        ceiling_box, qOverload<double>(&QDoubleSpinBox::valueChanged), value_box,
        &QDoubleSpinBox::setMaximum);
    };
  keep_below(speed_box_, speed_ceiling_box_);
  keep_below(yaw_rate_box_, yaw_rate_ceiling_box_);

  auto * layout = new QVBoxLayout(this);
  layout->addWidget(command_group);
  layout->addWidget(limits_group);
  layout->addStretch();

  updateFrameNameVisibility();
  connect(message_type_box_, qOverload<int>(&QComboBox::currentIndexChanged), this, [this] {
    updateFrameNameVisibility();
    Q_EMIT settingsChanged();
  });
  connect(
    input_mode_box_, qOverload<int>(&QComboBox::currentIndexChanged), this,
    &SettingsTabWidget::settingsChanged);
  // Not on each letter, or a publisher starts for each half-typed topic name.
  connect(topic_edit_, &QLineEdit::editingFinished, this, &SettingsTabWidget::settingsChanged);
  connect(frame_name_edit_, &QLineEdit::editingFinished, this, &SettingsTabWidget::settingsChanged);
}

QDoubleSpinBox * SettingsTabWidget::addLimit(
  QFormLayout * form, const QString & label, double value)
{
  auto * box = new QDoubleSpinBox(this);
  box->setSingleStep(0.1);
  box->setValue(value);
  form->addRow(label, box);
  connect(
    box, qOverload<double>(&QDoubleSpinBox::valueChanged), this,
    &SettingsTabWidget::settingsChanged);
  return box;
}

void SettingsTabWidget::stepLimits(double speed_step_m_s, double yaw_rate_step_rad_s)
{
  // The spin boxes keep the values in range and report the change.
  speed_box_->setValue(speed_box_->value() + speed_step_m_s);
  yaw_rate_box_->setValue(yaw_rate_box_->value() + yaw_rate_step_rad_s);
}

void SettingsTabWidget::updateFrameNameVisibility()
{
  const bool has_frame_name =
    message_type_box_->currentIndex() == static_cast<int>(MessageType::kTwistStamped);
  frame_name_edit_->setVisible(has_frame_name);
  command_form_->labelForField(frame_name_edit_)->setVisible(has_frame_name);
}

TeleopSettings SettingsTabWidget::settings() const
{
  return {
    topic_edit_->text().trimmed(),
    static_cast<MessageType>(message_type_box_->currentIndex()),
    frame_name_edit_->text().trimmed(),
    static_cast<InputMode>(input_mode_box_->currentIndex()),
    {speed_box_->value(), yaw_rate_box_->value(), sideways_speed_box_->value()}};
}

void SettingsTabWidget::loadWidget(const rviz_common::Config & config)
{
  {
    const QSignalBlocker one_signal_after_all_values(this);
    QString text;
    if (config.mapGetString("Topic", &text)) {
      topic_edit_->setText(text);
    }
    if (config.mapGetString("Message Type", &text)) {
      message_type_box_->setCurrentText(text);
    }
    if (config.mapGetString("Frame Name", &text)) {
      frame_name_edit_->setText(text);
    }
    if (config.mapGetString("Input", &text)) {
      input_mode_box_->setCurrentText(text);
    }
    float value;
    if (config.mapGetFloat("Speed Ceiling", &value)) {
      speed_ceiling_box_->setValue(value);
    }
    if (config.mapGetFloat("Yaw Rate Ceiling", &value)) {
      yaw_rate_ceiling_box_->setValue(value);
    }
    if (config.mapGetFloat("Max Speed", &value)) {
      speed_box_->setValue(value);
    }
    if (config.mapGetFloat("Max Yaw Rate", &value)) {
      yaw_rate_box_->setValue(value);
    }
    if (config.mapGetFloat("Max Sideways Speed", &value)) {
      sideways_speed_box_->setValue(value);
    }
  }
  Q_EMIT settingsChanged();
}

void SettingsTabWidget::saveWidget(rviz_common::Config config) const
{
  config.mapSetValue("Topic", topic_edit_->text());
  config.mapSetValue("Message Type", message_type_box_->currentText());
  config.mapSetValue("Frame Name", frame_name_edit_->text());
  config.mapSetValue("Input", input_mode_box_->currentText());
  config.mapSetValue("Max Speed", speed_box_->value());
  config.mapSetValue("Max Yaw Rate", yaw_rate_box_->value());
  config.mapSetValue("Max Sideways Speed", sideways_speed_box_->value());
  config.mapSetValue("Speed Ceiling", speed_ceiling_box_->value());
  config.mapSetValue("Yaw Rate Ceiling", yaw_rate_ceiling_box_->value());
}

}  // namespace teleop_rviz_plugin
