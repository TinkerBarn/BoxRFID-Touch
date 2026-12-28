#pragma once

#include <stddef.h>
#include <stdint.h>
#include "../model/tag_record.h"

namespace boxrfid {

struct QidiCfgMaterial {
  uint8_t id;
  uint16_t nozzleMin, nozzleMax, boxMin, boxMax;
  char name[48];
  char type[32];
};

struct QidiCfgColor { uint8_t id; uint32_t rgb; };
struct QidiCfgVendor { uint8_t id; char name[48]; };

constexpr size_t kQidiCfgMaxBytes = 24 * 1024;

// Storage is SD when present, otherwise the existing SPIFFS partition.
bool qidiCfgBegin();
void qidiCfgSetTouchBusCallbacks(void (*pauseTouch)(), void (*restoreTouch)());
enum class CfgResult { Ok, Invalid, NoMemory, Storage };
CfgResult qidiCfgImport(const char* cfg, size_t length);
bool qidiCfgValidate(const char* cfg, size_t length);
bool qidiCfgReset();
bool qidiCfgUsingCustom();
const char* qidiCfgStorageName();
uint8_t qidiCfgVendorCount();
const QidiCfgMaterial* qidiCfgMaterial(uint8_t id);
const QidiCfgColor* qidiCfgColor(uint8_t id);
const QidiCfgColor* qidiCfgColorAt(uint8_t index);
uint8_t qidiCfgColorCount();
const QidiCfgVendor* qidiCfgVendor(uint8_t id);
MaterialCatalog qidiCfgMaterialCatalog();

} // namespace boxrfid
