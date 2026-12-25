#include "teleop_rviz_plugin/teleop_display.hpp"

#include <rviz_common/display_context.hpp>

namespace teleop_rviz_plugin
{

TeleopDisplay::~TeleopDisplay()
{
  delete frame_;
}

void TeleopDisplay::onInitialize()
{
  Display::onInitialize();
  frame_ = new TeleopFrame(context_->getRosNodeAbstraction().lock()->get_raw_node());
  // RViz docks the window, and shows or hides it with the checkbox of this display.
  setAssociatedWidget(frame_);
}

void TeleopDisplay::onDisable()
{
  if (frame_) {
    frame_->stop();
  }
}

void TeleopDisplay::load(const rviz_common::Config & config)
{
  Display::load(config);
  if (frame_) {
    frame_->loadWidget(config);
  }
}

void TeleopDisplay::save(rviz_common::Config config) const
{
  Display::save(config);
  if (frame_) {
    frame_->saveWidget(config);
  }
}

}  // namespace teleop_rviz_plugin
