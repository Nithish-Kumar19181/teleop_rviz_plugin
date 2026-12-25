#pragma once

#include <QPointer>
#include <rviz_common/config.hpp>
#include <rviz_common/display.hpp>

#include "teleop_rviz_plugin/teleop_frame.hpp"

namespace teleop_rviz_plugin
{

class TeleopDisplay : public rviz_common::Display
{
  Q_OBJECT

public:
  ~TeleopDisplay() override;

  void load(const rviz_common::Config & config) override;
  void save(rviz_common::Config config) const override;

protected:
  void onInitialize() override;
  void onDisable() override;

private:
  // RViz can delete the window first when it closes.
  QPointer<TeleopFrame> frame_;
};

}  // namespace teleop_rviz_plugin
