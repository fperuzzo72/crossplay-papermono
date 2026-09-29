#pragma once

// RETROCOMPUTER: boot the other app slot, where RetroComputer lives.
//
// Only in CROSSPLAY_RETRO_SLOT builds (the papermono-retro env). The row opens
// this; this finds RetroComputer in the other OTA slot (util/RetroSlot.h),
// says so on the panel and restarts into it. RetroComputer's boot menu has the
// way back. With nothing there it says that instead, and Back leaves.

#include <memory>

#include "../../activities/Activity.h"

class RetroActivity final : public Activity {
 public:
  RetroActivity(GfxRenderer& renderer, MappedInputManager& mappedInput) : Activity("Retro", renderer, mappedInput) {}
  ~RetroActivity() override = default;

  static std::unique_ptr<Activity> create(GfxRenderer& renderer, MappedInputManager& mappedInput);

  void onEnter() override;
  void loop() override;
  void render(RenderLock&&) override;

 private:
  bool found = false;
  bool switching = false;
};
