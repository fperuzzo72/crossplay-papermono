#include "RetroActivity.h"

#include <Logging.h>
#include <Memory.h>

#include "../../components/UITheme.h"
#include "../../util/RetroSlot.h"
#include "../Shelf.h"
#include "fontIds.h"

std::unique_ptr<Activity> RetroActivity::create(GfxRenderer& renderer, MappedInputManager& mappedInput) {
  return makeUniqueNoThrow<RetroActivity>(renderer, mappedInput);
}

void RetroActivity::onEnter() {
  Activity::onEnter();
  found = retro_slot::find() != nullptr;
  switching = found;
  requestUpdate();
}

void RetroActivity::loop() {
  // The screen saying where we are going is up before the switch: the restart
  // leaves the panel showing whatever was last drawn until RetroComputer draws.
  if (switching) {
    switching = false;
    retro_slot::bootInto();
    LOG_ERR("RETRO", "could not switch to RetroComputer");
    found = false;
    requestUpdate();
    return;
  }
  if (mappedInput.wasReleased(MappedInputManager::Button::Back)) {
    shelf::leave(renderer, mappedInput);
  }
}

void RetroActivity::render(RenderLock&&) {
  const auto& metrics = UITheme::getInstance().getMetrics();
  const int sw = renderer.getScreenWidth();
  const int sh = renderer.getScreenHeight();

  renderer.clearScreen();
  GUI.drawHeader(renderer, Rect{0, metrics.topPadding, sw, metrics.headerHeight}, "RetroComputer");

  const int bodyY = metrics.topPadding + metrics.headerHeight + metrics.verticalSpacing;
  const int bodyH = sh - bodyY - metrics.buttonHintsHeight - metrics.verticalSpacing;
  UITheme::drawCenteredWrappedText(renderer, Rect{0, bodyY, sw, bodyH}, UI_12_FONT_ID,
                                   found ? "Starting RetroComputer. Its boot menu has the way back to CrossPlay."
                                         : "RetroComputer is not installed in the other app slot.",
                                   4);

  if (!found) {
    const auto labels = mappedInput.mapLabels("Back", "", "", "");
    GUI.drawButtonHints(renderer, labels.btn1, labels.btn2, labels.btn3, labels.btn4);
  }
  renderer.displayBuffer();
}
