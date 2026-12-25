#include "teleop_rviz_plugin/joystick_widget.hpp"

#include <algorithm>
#include <cmath>

#include <QKeyEvent>
#include <QMouseEvent>
#include <QPainter>

namespace teleop_rviz_plugin
{

JoystickWidget::JoystickWidget(QWidget * parent) : QWidget(parent)
{
  setMinimumSize(160, 160);
  setFocusPolicy(Qt::ClickFocus);
  setCursor(Qt::OpenHandCursor);
  setToolTip("Drag to drive. Hold Shift to move sideways. Space stops the robot.");
}

void JoystickWidget::release()
{
  is_dragging_ = false;
  if (stick_.is_released()) {
    return;
  }
  stick_ = StickPosition{};
  update();
  Q_EMIT stickMoved(stick_);
}

void JoystickWidget::focusOutEvent(QFocusEvent * event)
{
  release();
  QWidget::focusOutEvent(event);
}

void JoystickWidget::hideEvent(QHideEvent * event)
{
  release();
  QWidget::hideEvent(event);
}

void JoystickWidget::keyPressEvent(QKeyEvent * event)
{
  if (event->key() == Qt::Key_Space) {
    release();
  } else {
    QWidget::keyPressEvent(event);
  }
}

void JoystickWidget::mousePressEvent(QMouseEvent * event)
{
  if (event->button() == Qt::LeftButton) {
    is_dragging_ = true;
    moveKnob(*event);
  }
}

void JoystickWidget::mouseMoveEvent(QMouseEvent * event)
{
  if (is_dragging_) {
    moveKnob(*event);
  }
}

void JoystickWidget::mouseReleaseEvent(QMouseEvent * event)
{
  if (event->button() == Qt::LeftButton) {
    release();
  }
}

double JoystickWidget::padRadius_px() const
{
  return std::min(width(), height()) / 2.0 - 2.0;
}

double JoystickWidget::knobTravel_px() const
{
  return padRadius_px() * (1.0 - kKnobShare);
}

void JoystickWidget::moveKnob(const QMouseEvent & event)
{
  const QPointF offset_px = event.localPos() - QRectF(rect()).center();
  const double distance_px = std::hypot(offset_px.x(), offset_px.y());
  // Outside the travel, the knob stays on the edge in the direction of the mouse.
  const double scale_px = std::max(distance_px, knobTravel_px());
  // The screen's y axis points down and its x axis points right.
  stick_.forward = -offset_px.y() / scale_px;
  stick_.left = -offset_px.x() / scale_px;
  stick_.is_sideways = event.modifiers().testFlag(Qt::ShiftModifier);
  update();
  Q_EMIT stickMoved(stick_);
}

void JoystickWidget::paintEvent(QPaintEvent *)
{
  const double radius_px = padRadius_px();
  const QPointF knob_px = QPointF(-stick_.left, -stick_.forward) * knobTravel_px();

  QPainter painter(this);
  painter.setRenderHint(QPainter::Antialiasing);
  painter.translate(QRectF(rect()).center());
  painter.setPen(QPen(palette().color(QPalette::Mid), 2.0));
  painter.setBrush(palette().color(QPalette::Base));
  painter.drawEllipse(QPointF(), radius_px, radius_px);
  painter.drawLine(QPointF(-radius_px, 0.0), QPointF(radius_px, 0.0));
  painter.drawLine(QPointF(0.0, -radius_px), QPointF(0.0, radius_px));

  const QColor knob_color = palette().color(QPalette::Highlight);
  painter.setPen(QPen(knob_color, 4.0));
  painter.drawLine(QPointF(), knob_px);
  painter.setBrush(knob_color);
  painter.drawEllipse(knob_px, radius_px * kKnobShare, radius_px * kKnobShare);
}

}  // namespace teleop_rviz_plugin
