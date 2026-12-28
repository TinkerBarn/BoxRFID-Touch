#pragma once
#include "qidi_cfg.h"
#include <memory>

namespace boxrfid {
struct Catalog {
  QidiCfgMaterial materials[51]{};
  MaterialIdName items[50]{};
  QidiCfgColor colors[24]{};
  std::unique_ptr<QidiCfgVendor[]> vendors;
  uint8_t materialCount = 0, colorCount = 0, vendorCount = 0;
};

// Build a separate catalog. Publish only after the backing file is safe.
CfgResult parseCatalog(const char* cfg, size_t length, std::unique_ptr<Catalog>& out);
void activateCatalog(std::unique_ptr<Catalog> catalog);
}
