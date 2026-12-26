#include "teleop_rviz_plugin/keyboard_widget.hpp"

#include <QGridLayout>
#include <QKeyEvent>

namespace teleop_rviz_plugin
{

KeyboardWidget::KeyboardWidget(QWidget * parent) : QWidget(parent)
{
  setFocusPolicy(Qt::StrongFocus);
  hint_label_ = new QLabel("Click here to use the keys", this);
  hint_label_->setAlignment(Qt::AlignCenter);

  auto * layout = new QGridLayout(this);
  layout->addWidget(addKeyButton(Qt::Key_W, "W  ↑"), 0, 1);
  layout->addWidget(addKeyButton(Qt::Key_A, "A  ←"), 1, 0);
  layout->addWidget(addKeyButton(Qt::Key_S, "S  ↓"), 1, 1);
  layout->addWidget(addKeyButton(Qt::Key_D, "D  →"), 1, 2);

  speed_label_ = new QLabel(this);
  yaw_rate_label_ = new QLabel(this);
  speed_label_->setAlignment(Qt::AlignCenter);
  yaw_rate_label_->setAlignment(Qt::AlignCenter);
  layout->addWidget(addStepButton(Qt::Key_Q, "Q  −"), 2, 0);
  layout->addWidget(speed_label_, 2, 1);
  layout->addWidget(addStepButton(Qt::Key_E, "E  +"), 2, 2);
  layout->addWidget(addStepButton(Qt::Key_Z, "Z  −"), 3, 0);
  layout->addWidget(yaw_rate_label_, 3, 1);
  layout->addWidget(addStepButton(Qt::Key_C, "C  +"), 3, 2);
  layout->addWidget(hint_label_, 4, 0, 1, 3);
  setLimits(TeleopLimits());
}

QPushButton * KeyboardWidget::addStepButton(int key, const QString & text)
{
  auto * button = new QPushButton(text, this);
  button->setFocusPolicy(Qt::NoFocus);
  button->setAutoRepeat(true);
  connect(button, &QPushButton::clicked, this, [this, key] {
    setFocus();
    stepLimit(key);
  });
  return button;
}

bool KeyboardWidget::stepLimit(int key)
{
  switch (key) {
    case Qt::Key_E: Q_EMIT limitsStepped(kSpeedStep_m_s, 0.0); return true;
    case Qt::Key_Q: Q_EMIT limitsStepped(-kSpeedStep_m_s, 0.0); return true;
    case Qt::Key_C: Q_EMIT limitsStepped(0.0, kYawRateStep_rad_s); return true;
    case Qt::Key_Z: Q_EMIT limitsStepped(0.0, -kYawRateStep_rad_s); return true;
    default: return false;
  }
}

void KeyboardWidget::setLimits(const TeleopLimits & limits)
{
  speed_label_->setText(QString("Set %1 m/s").arg(limits.max_speed_m_s, 0, 'f', 2));
  yaw_rate_label_->setText(QString("Set %1 rad/s").arg(limits.max_yaw_rate_rad_s, 0, 'f', 2));
}

QPushButton * KeyboardWidget::addKeyButton(int key, const QString & text)
{
  auto * button = new QPushButton(text, this);
  button->setMinimumSize(48, 48);
  button->setSizePolicy(QSizePolicy::Expanding, QSizePolicy::Expanding);
  // The focus must stay on this widget, or the keys stop working.
  button->setFocusPolicy(Qt::NoFocus);
  connect(button, &QPushButton::pressed, this, [this, key] {
    setFocus();
    setKeyHeld(key, true);
  });
  connect(button, &QPushButton::released, this, [this, key] { setKeyHeld(key, false); });
  buttons_[key] = button;
  return button;
}

int KeyboardWidget::driveKey(int key)
{
  switch (key) {
    case Qt::Key_Up: return Qt::Key_W;
    case Qt::Key_Left: return Qt::Key_A;
    case Qt::Key_Down: return Qt::Key_S;
    case Qt::Key_Right: return Qt::Key_D;
    default: return key;
  }
}

void KeyboardWidget::setKeyHeld(int key, bool is_held)
{
  if (is_held) {
    held_keys_.insert(key);
  } else {
    held_keys_.erase(key);
  }
  if (const auto button = buttons_.find(key); button != buttons_.end()) {
    button->second->setDown(is_held);
  }
  const auto held = [this](int drive_key) { return static_cast<double>(held_keys_.count(drive_key)); };
  Q_EMIT stickMoved(StickPosition{
    held(Qt::Key_W) - held(Qt::Key_S), held(Qt::Key_A) - held(Qt::Key_D),
    held_keys_.count(Qt::Key_Shift) > 0});
}

void KeyboardWidget::release()
{
  const std::set<int> keys_to_release = held_keys_;
  for (const int key : keys_to_release) {
    setKeyHeld(key, false);
  }
}

void KeyboardWidget::focusInEvent(QFocusEvent * event)
{
  hint_label_->setText("Keys are on. Shift: sideways. Space: stop.");
  QWidget::focusInEvent(event);
}

void KeyboardWidget::focusOutEvent(QFocusEvent * event)
{
  hint_label_->setText("Click here to use the keys");
  release();
  QWidget::focusOutEvent(event);
}

void KeyboardWidget::hideEvent(QHideEvent * event)
{
  release();
  QWidget::hideEvent(event);
}

void KeyboardWidget::keyPressEvent(QKeyEvent * event)
{
  const int key = driveKey(event->key());
  // Auto repeat passes, so that a held key ramps the value. Ctrl shortcuts belong to RViz.
  if (!(event->modifiers() & Qt::ControlModifier) && stepLimit(key)) {
    return;
  }
  if (key == Qt::Key_Space) {
    release();
  } else if (buttons_.count(key) == 0 && key != Qt::Key_Shift) {
    QWidget::keyPressEvent(event);
  } else if (!event->isAutoRepeat()) {
    setKeyHeld(key, true);
  }
}

void KeyboardWidget::keyReleaseEvent(QKeyEvent * event)
{
  const int key = driveKey(event->key());
  if (held_keys_.count(key) == 0) {
    QWidget::keyReleaseEvent(event);
  } else if (!event->isAutoRepeat()) {
    setKeyHeld(key, false);
  }
}

}  // namespace teleop_rviz_plugin
