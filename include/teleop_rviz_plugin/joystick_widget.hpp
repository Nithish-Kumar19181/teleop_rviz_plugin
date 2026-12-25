#pragma once

#include <QWidget>

#include "teleop_rviz_plugin/teleop_command.hpp"

namespace teleop_rviz_plugin
{

// A round pad with a knob. The knob follows the mouse and returns to the center on release.
class JoystickWidget : public QWidget
{
  Q_OBJECT

public:
  explicit JoystickWidget(QWidget * parent = nullptr);

  void release();

Q_SIGNALS:
  void stickMoved(const teleop_rviz_plugin::StickPosition & stick);

protected:
  void focusOutEvent(QFocusEvent * event) override;
  void hideEvent(QHideEvent * event) override;
  void keyPressEvent(QKeyEvent * event) override;
  void mouseMoveEvent(QMouseEvent * event) override;
  void mousePressEvent(QMouseEvent * event) override;
  void mouseReleaseEvent(QMouseEvent * event) override;
  void paintEvent(QPaintEvent * event) override;

private:
  static constexpr double kKnobShare = 0.25;  // Knob radius, as a share of the pad radius

  double padRadius_px() const;
  double knobTravel_px() const;
  void moveKnob(const QMouseEvent & event);

  StickPosition stick_;
  bool is_dragging_ = false;
};

}  // namespace teleop_rviz_plugin
