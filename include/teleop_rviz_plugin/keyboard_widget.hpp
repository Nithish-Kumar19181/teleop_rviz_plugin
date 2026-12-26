#pragma once

#include <map>
#include <set>

#include <QLabel>
#include <QPushButton>
#include <QWidget>

#include "teleop_rviz_plugin/teleop_command.hpp"

namespace teleop_rviz_plugin
{

// W A S D or the arrow keys drive. E Q change the speed and C Z the yaw rate. The keys work
// only while this widget has the focus.
class KeyboardWidget : public QWidget
{
  Q_OBJECT

public:
  explicit KeyboardWidget(QWidget * parent = nullptr);

  void release();
  void setLimits(const TeleopLimits & limits);

Q_SIGNALS:
  void stickMoved(const teleop_rviz_plugin::StickPosition & stick);
  void limitsStepped(double speed_step_m_s, double yaw_rate_step_rad_s);

protected:
  void focusInEvent(QFocusEvent * event) override;
  void focusOutEvent(QFocusEvent * event) override;
  void hideEvent(QHideEvent * event) override;
  void keyPressEvent(QKeyEvent * event) override;
  void keyReleaseEvent(QKeyEvent * event) override;

private:
  static constexpr double kSpeedStep_m_s = 0.05;
  static constexpr double kYawRateStep_rad_s = 0.1;

  static int driveKey(int key);
  // False when the key does not change a limit.
  bool stepLimit(int key);
  QPushButton * addStepButton(int key, const QString & text);
  QPushButton * addKeyButton(int key, const QString & text);
  void setKeyHeld(int key, bool is_held);

  std::map<int, QPushButton *> buttons_;
  std::set<int> held_keys_;
  QLabel * hint_label_;
  QLabel * speed_label_;
  QLabel * yaw_rate_label_;
};

}  // namespace teleop_rviz_plugin
