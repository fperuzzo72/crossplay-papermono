#pragma once

// RetroComputer in the other app slot.
//
// On the owner's Paper Mono this fork shares the flash with RetroComputer
// (github.com/fperuzzo72/RetroComputer-MultiBoard: MSX, Spectrum and
// Macintosh emulators), one in each OTA slot of the same partition table.
// Two things follow from that, and this is where both are decided:
//
//   * CROSSPLAY_RETRO_SLOT builds offer a RETROCOMPUTER row under APPS that
//     makes the other slot the one that boots, and restarts into it.
//     RetroComputer's own boot menu has the way back ("Voltar ao CrossPlay").
//
//   * EVERY build refuses to self-update over it. esp_ota_get_next_update_
//     partition() is RetroComputer's slot, so an OTA, SD or dev flash would
//     silently erase it. Refusing costs a build that never meets
//     RetroComputer nothing: the check only answers yes when it is there.
//
// How RetroComputer is recognised. Not by its esp_app_desc_t: under the
// pioarduino platform every Arduino build, this fork included, carries the
// core libraries' descriptor (project "arduino-lib-builder", version
// "ee57070"), so the two slots' descriptors are identical and the M5PaperS3
// CrossPoint port's destHoldsForeignApp() comparison would call them the
// same app. RetroComputer instead embeds a marker string (below) that it
// prints at boot so the linker keeps it; this looks for it in the slot's
// image. Read once per boot and remembered.

#include <esp_partition.h>

namespace retro_slot {

// RetroComputer carries "RetroComputer-MultiBoard app slot marker v1"
// verbatim (src/boards/eink/main.cpp); change both or neither. Here it is
// kept with every byte one higher and put together only when searched for:
// held verbatim, this firmware would contain the marker too, and a copy of
// CrossPlay in the other slot would be taken for RetroComputer. Defined in
// RetroSlot.cpp and read through a volatile pointer, so the compiler cannot
// work the real string out ahead of time and store it after all.
extern const char kMarkerShifted[];

// The OTA slot holding RetroComputer, or nullptr.
const esp_partition_t* find();

// True if `dest` is RetroComputer's slot: an update must not be written there.
bool holdsRetro(const esp_partition_t* dest);

// Make RetroComputer's slot the one that boots, and restart. Returns only
// if that failed (no RetroComputer, or otadata would not take it).
bool bootInto();

}  // namespace retro_slot
