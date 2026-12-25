#pragma once

#include <map>
#include <set>

#include <QLabel>
#include <QPushButton>
#include <QWidget>

#include "teleop_rviz_plugin/teleop_command.hpp"

namespace teleop_rviz_plugin
{

// W A S D or the arrow keys. The keys work only while this widget has the focus.
class KeyboardWidget : public QWidget
{
  Q_OBJECT

public:
  explicit KeyboardWidget(QWidget * parent = nullptr);

  void release();

Q_SIGNALS:
  void stickMoved(const teleop_rviz_plugin::StickPosition & stick);

protected:
  void focusInEvent(QFocusEvent * event) override;
  void focusOutEvent(QFocusEvent * event) override;
  void hideEvent(QHideEvent * event) override;
  void keyPressEvent(QKeyEvent * event) override;
  void keyReleaseEvent(QKeyEvent * event) override;

private:
  static int driveKey(int key);
  QPushButton * addKeyButton(int key, const QString & text);
  void setKeyHeld(int key, bool is_held);

  std::map<int, QPushButton *> buttons_;
  std::set<int> held_keys_;
  QLabel * hint_label_;
};

}  // namespace teleop_rviz_plugin
