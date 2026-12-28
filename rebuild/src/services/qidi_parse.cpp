#include "qidi_parse.h"
#include <ctype.h>
#include <string.h>
#include <new>

namespace boxrfid {
namespace {
constexpr uint8_t MAX_MATERIAL_ID = 50;
constexpr uint8_t MAX_COLOR_ID = 24;
constexpr uint8_t MAX_VENDOR_ID = 255;
constexpr size_t MAX_LINE = 512;
std::unique_ptr<Catalog> active;

struct ParseState {
  QidiCfgMaterial material{};
  uint8_t materialKeys = 0;
  bool materialSection = false;
  bool seenMaterial[MAX_MATERIAL_ID + 1] = {};
  bool seenColor[MAX_COLOR_ID + 1] = {};
  bool seenVendor[MAX_VENDOR_ID + 1] = {};
  bool colorsSection = false;
  bool vendorsSection = false;
  uint8_t materialCount = 0, colorCount = 0, vendorCount = 0;
  bool qidiVendor = false, colorsSeen = false, vendorsSeen = false;
  Catalog* out = nullptr;
};

void trim(char*& begin, char*& end) {
  while (begin < end && (*begin == ' ' || *begin == '\t' || *begin == '\r')) ++begin;
  while (end > begin && (end[-1] == ' ' || end[-1] == '\t' || end[-1] == '\r')) --end;
  *end = '\0';
}

bool parseUnsigned(const char* text, uint16_t max, uint16_t& out) {
  if (!text || !*text) { out = 0; return true; }
  uint32_t n = 0;
  for (const char* p = text; *p; ++p) {
    if (*p < '0' || *p > '9') return false;
    n = n * 10 + static_cast<uint8_t>(*p - '0');
    if (n > max) return false;
  }
  out = static_cast<uint16_t>(n);
  return true;
}

bool copyValue(char* dst, size_t cap, const char* src) {
  const size_t n = strlen(src);
  if (n >= cap) return false;
  memcpy(dst, src, n + 1);
  return true;
}

bool finishMaterial(ParseState& state) {
  if (!state.materialSection) return true;
  QidiCfgMaterial& m = state.material;
  state.materialSection = false;
  // QIDI reserves unused [filaN] slots, sometimes with missing temperature keys.
  if (!m.name[0]) return !m.type[0] && !m.nozzleMin && !m.nozzleMax && !m.boxMin && !m.boxMax;
  if (!m.type[0] || state.materialKeys != 0x3f) return false;
  if (m.nozzleMax && m.nozzleMin > m.nozzleMax) return false;
  if (m.boxMax && m.boxMin > m.boxMax) return false;
  if (state.out) state.out->materials[m.id] = m;
  ++state.materialCount;
  return true;
}

bool parseHex(const char* value, uint32_t& rgb) {
  if (strlen(value) != 7 || value[0] != '#') return false;
  uint32_t result = 0;
  for (uint8_t i = 1; i < 7; ++i) {
    const char c = value[i];
    if (!isxdigit(static_cast<unsigned char>(c))) return false;
    result = (result << 4) | static_cast<uint32_t>(isdigit(static_cast<unsigned char>(c))
      ? c - '0' : (tolower(static_cast<unsigned char>(c)) - 'a' + 10));
  }
  rgb = result;
  return true;
}

bool parseLine(ParseState& state, char* line) {
  char* begin = line;
  char* end = line + strlen(line);
  trim(begin, end);
  if (!*begin || *begin == '#' || *begin == ';') return true;
  if (*begin == '[') {
    if (!finishMaterial(state) || end[-1] != ']') return false;
    char* section = begin + 1;
    --end;
    trim(section, end);
    state.colorsSection = strcmp(section, "colordict") == 0;
    state.vendorsSection = strcmp(section, "vendor_list") == 0;
    state.materialSection = false;
    if (state.colorsSection || state.vendorsSection) {
      bool& seen = state.colorsSection ? state.colorsSeen : state.vendorsSeen;
      if (seen) return false;
      seen = true;
      return true;
    }
    if (strncmp(section, "fila", 4) != 0) return false;
    uint16_t id = 0;
    if (!parseUnsigned(section + 4, MAX_MATERIAL_ID, id) || !id || state.seenMaterial[id]) return false;
    state.seenMaterial[id] = true;
    state.material = {};
    state.material.id = static_cast<uint8_t>(id);
    state.materialKeys = 0;
    state.materialSection = true;
    return true;
  }
  char* equals = strchr(begin, '=');
  if (!equals) return false;
  *equals = '\0';
  char* key = begin;
  char* keyEnd = equals;
  char* value = equals + 1;
  char* valueEnd = end;
  trim(key, keyEnd);
  trim(value, valueEnd);
  if (state.materialSection) {
    uint8_t bit = 0;
    if (!strcmp(key, "filament")) bit = 1;
    else if (!strcmp(key, "type")) bit = 2;
    else if (!strcmp(key, "min_temp")) bit = 4;
    else if (!strcmp(key, "max_temp")) bit = 8;
    else if (!strcmp(key, "box_min_temp")) bit = 16;
    else if (!strcmp(key, "box_max_temp")) bit = 32;
    else return false;
    if (state.materialKeys & bit) return false;
    state.materialKeys |= bit;
    QidiCfgMaterial& m = state.material;
    if (bit == 1) return copyValue(m.name, sizeof(m.name), value);
    if (bit == 2) return copyValue(m.type, sizeof(m.type), value);
    uint16_t* target = bit == 4 ? &m.nozzleMin : bit == 8 ? &m.nozzleMax :
                       bit == 16 ? &m.boxMin : &m.boxMax;
    return parseUnsigned(value, 500, *target);
  }
  uint16_t id = 0;
  if (state.colorsSection) {
    uint32_t rgb;
    if (!parseUnsigned(key, MAX_COLOR_ID, id) || !id || state.seenColor[id] || !parseHex(value, rgb)) return false;
    state.seenColor[id] = true;
    if (state.out) state.out->colors[state.colorCount] = {static_cast<uint8_t>(id), rgb};
    ++state.colorCount;
    return true;
  }
  if (state.vendorsSection) {
    if (!*key || !*value || !parseUnsigned(key, MAX_VENDOR_ID, id) ||
        state.seenVendor[id] || state.vendorCount >= 160 || strlen(value) >= sizeof(QidiCfgVendor::name))
      return false;
    state.seenVendor[id] = true;
    if (state.out) {
      auto& vendor = state.out->vendors[state.vendorCount];
      vendor.id = static_cast<uint8_t>(id);
      copyValue(vendor.name, sizeof(vendor.name), value);
    }
    ++state.vendorCount;
    if (id == 1 && !strcmp(value, "QIDI")) state.qidiVendor = true;
    return true;
  }
  return false;
}

bool parse(const char* data, size_t length, Catalog* out, uint8_t& vendorCount) {
  if (!data || !length || length > kQidiCfgMaxBytes) return false;
  ParseState state;
  state.out = out;
  if (length >= 3 && static_cast<uint8_t>(data[0]) == 0xef &&
      static_cast<uint8_t>(data[1]) == 0xbb && static_cast<uint8_t>(data[2]) == 0xbf) {
    data += 3; length -= 3;
  }
  char line[MAX_LINE + 1];
  size_t used = 0;
  for (size_t i = 0; i <= length; ++i) {
    const char ch = i == length ? '\n' : data[i];
    if (ch == '\n') {
      line[used] = '\0';
      if (!parseLine(state, line)) return false;
      used = 0;
    } else {
      if ((static_cast<uint8_t>(ch) < 0x20 && ch != '\r' && ch != '\t') || ch == 127) return false;
      if (used == MAX_LINE) return false;
      line[used++] = ch;
    }
  }
  if (!finishMaterial(state) || !state.materialCount || !state.colorCount || !state.qidiVendor ||
      state.materialCount + state.colorCount + state.vendorCount > 160) return false;
  vendorCount = state.vendorCount;
  if (out) {
    out->vendorCount = vendorCount;
    out->colorCount = state.colorCount;
    for (uint8_t id = 1; id <= MAX_MATERIAL_ID; ++id)
      if (out->materials[id].name[0]) out->items[out->materialCount++] = {id, out->materials[id].name};
  }
  return true;
}
} // namespace

bool qidiCfgValidate(const char* cfg, size_t length) {
  uint8_t ignored;
  return parse(cfg, length, nullptr, ignored);
}

CfgResult parseCatalog(const char* cfg, size_t length, std::unique_ptr<Catalog>& out) {
  uint8_t count;
  if (!parse(cfg, length, nullptr, count)) return CfgResult::Invalid;
  std::unique_ptr<Catalog> next(new (std::nothrow) Catalog);
  if (!next) return CfgResult::NoMemory;
  next->vendors.reset(new (std::nothrow) QidiCfgVendor[count]);
  if (!next->vendors) return CfgResult::NoMemory;
  if (!parse(cfg, length, next.get(), count)) return CfgResult::Invalid;
  out = std::move(next);
  return CfgResult::Ok;
}

void activateCatalog(std::unique_ptr<Catalog> catalog) { active = std::move(catalog); }
bool qidiCfgUsingCustom() { return !!active; }
uint8_t qidiCfgVendorCount() { return active ? active->vendorCount : 2; }
const QidiCfgMaterial* qidiCfgMaterial(uint8_t id) {
  return active && id <= MAX_MATERIAL_ID && active->materials[id].name[0] ? &active->materials[id] : nullptr;
}
const QidiCfgColor* qidiCfgColor(uint8_t id) {
  if (active) for (uint8_t i=0; i<active->colorCount; ++i)
    if (active->colors[i].id == id) return &active->colors[i];
  return nullptr;
}
const QidiCfgColor* qidiCfgColorAt(uint8_t index) {
  return active && index < active->colorCount ? &active->colors[index] : nullptr;
}
uint8_t qidiCfgColorCount() { return active ? active->colorCount : 0; }
const QidiCfgVendor* qidiCfgVendor(uint8_t id) {
  if (active) for (uint8_t i=0; i<active->vendorCount; ++i)
    if (active->vendors[i].id == id) return &active->vendors[i];
  return nullptr;
}
MaterialCatalog qidiCfgMaterialCatalog() {
  return active ? MaterialCatalog{active->items, active->materialCount} : MaterialCatalog{nullptr, 0};
}
} // namespace boxrfid
