#include "RetroSlot.h"

#include <Arduino.h>
#include <Logging.h>
#include <esp_ota_ops.h>

#include <cstring>

#include "../network/OtaBootSwitch.h"

namespace retro_slot {

const char kMarkerShifted[] = "SfuspDpnqvufs.NvmujCpbse!bqq!tmpu!nbslfs!w2";

namespace {

// 0 unknown, 1 found in `found`, 2 not there.
int g_state = 0;
const esp_partition_t* g_found = nullptr;

// Stream the slot's image looking for kMarker. The image ends at the first
// 64 KiB of erased flash, so a 5 MB RetroComputer is read once, in well
// under a second, and an empty slot costs one block.
bool slotHasMarker(const esp_partition_t* p) {
  constexpr size_t kChunk = 4096;
  constexpr size_t kLen = 43;   // strlen of the marker
  char kMarker[kLen + 1];
  const volatile char* shifted = kMarkerShifted;
  for (size_t i = 0; i < kLen; i++) kMarker[i] = static_cast<char>(shifted[i] - 1);
  kMarker[kLen] = 0;
  static uint8_t buf[kChunk + kLen];
  size_t carry = 0;
  size_t erasedRun = 0;
  for (size_t off = 0; off < p->size; off += kChunk) {
    if (esp_partition_read(p, off, buf + carry, kChunk) != ESP_OK) return false;
    bool erased = true;
    for (size_t i = carry; i < carry + kChunk; i += 64) {
      if (buf[i] != 0xFF) {
        erased = false;
        break;
      }
    }
    erasedRun = erased ? erasedRun + kChunk : 0;
    if (erasedRun >= 65536) return false;
    const size_t n = carry + kChunk;
    for (size_t i = 0; i + kLen <= n; i++) {
      if (buf[i] == static_cast<uint8_t>(kMarker[0]) && memcmp(buf + i, kMarker, kLen) == 0) return true;
    }
    memmove(buf, buf + n - kLen, kLen);
    carry = kLen;
  }
  return false;
}

}  // namespace

const esp_partition_t* find() {
  if (g_state == 0) {
    const esp_partition_t* other = esp_ota_get_next_update_partition(nullptr);
    const unsigned long t0 = millis();
    g_found = (other && slotHasMarker(other)) ? other : nullptr;
    g_state = g_found ? 1 : 2;
    LOG_INF("RETRO", "RetroComputer %s (checked %s in %lums)", g_found ? "found" : "not found",
            other ? other->label : "no slot", millis() - t0);
  }
  return g_found;
}

bool holdsRetro(const esp_partition_t* dest) {
  const esp_partition_t* r = find();
  return r && dest && r->address == dest->address;
}

bool bootInto() {
  const esp_partition_t* r = find();
  if (!r) return false;
  if (!ota_boot::switchTo(r)) {
    LOG_ERR("RETRO", "otadata would not take %s", r->label);
    return false;
  }
  LOG_INF("RETRO", "booting RetroComputer in %s", r->label);
  delay(100);
  esp_restart();
  return false;
}

}  // namespace retro_slot
