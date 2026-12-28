#include "palette.h"
#include "../i18n/i18n.h"
#include "../services/qidi_cfg.h"

namespace boxrfid {
namespace ui {
namespace {

struct FilasColor { uint32_t rgb; const char* de; const char* en; const char* fr; };
// filas_list.cfg IDs start at 1. Keep this order for QIDI read and write.
constexpr FilasColor filas[] = {
  {0xFAFAFA, "Weiß", "White", "Blanc"},
  {0x060606, "Schwarz", "Black", "Noir"},
  {0xD9E3ED, "Hellblaugrau", "Light Blue Gray", "Gris bleuté clair"},
  {0x5CF30F, "Neongrün", "Neon Green", "Vert fluo"},
  {0x63E492, "Mintgrün", "Mint Green", "Vert menthe"},
  {0x2850FF, "Königsblau", "Royal Blue", "Bleu royal"},
  {0xFE98FE, "Hellmagenta", "Light Magenta", "Magenta clair"},
  {0xDFD628, "Zitronengelb", "Lemon Yellow", "Jaune citron"},
  {0x228332, "Waldgrün", "Forest Green", "Vert forêt"},
  {0x99DEFF, "Hellhimmelblau", "Light Sky Blue", "Bleu ciel clair"},
  {0x1714B0, "Ultramarinblau", "Ultramarine Blue", "Bleu outremer"},
  {0xCEC0FE, "Lavendel", "Lavender", "Lavande"},
  {0xCADE4B, "Limettengelb", "Lime Yellow", "Jaune citron vert"},
  {0x1353AB, "Kobaltblau", "Cobalt Blue", "Bleu cobalt"},
  {0x5EA9FD, "Himmelblau", "Sky Blue", "Bleu ciel"},
  {0xA878FF, "Violett", "Violet", "Violet"},
  {0xFE717A, "Korallenrosa", "Coral Pink", "Rose corail"},
  {0xFF362D, "Hellrot", "Bright Red", "Rouge vif"},
  {0xE2DFCD, "Cremeweiß", "Cream White", "Blanc crème"},
  {0x898F9B, "Blaugrau", "Blue Gray", "Gris bleuté"},
  {0x6E3812, "Dunkelbraun", "Dark Brown", "Brun foncé"},
  {0xCAC59F, "Khakibeige", "Khaki Beige", "Beige kaki"},
  {0xF28636, "Orange", "Orange", "Orange"},
  {0xB87F2B, "Ocker", "Ochre", "Ocre"},
};

struct Sample { uint32_t rgb; const char* de; const char* en; };
constexpr Sample palette[] = {
    {0xffffff, "Weiß", "White"},         {0x000000, "Schwarz", "Black"},
    {0x404040, "Dunkelgrau", "Dark gray"},{0x808080, "Grau", "Gray"},
    {0xc0c0c0, "Hellgrau", "Light gray"},{0xfff5dc, "Creme", "Cream"},
    {0xe2c69a, "Beige", "Beige"},        {0x815134, "Braun", "Brown"},
    {0xcc7d38, "Bronze", "Bronze"},      {0xe6b832, "Gold", "Gold"},
    {0xffff00, "Gelb", "Yellow"},        {0xffeba0, "Hellgelb", "Light yellow"},
    {0xff9200, "Orange", "Orange"},      {0xff754f, "Koralle", "Coral"},
    {0xff0000, "Rot", "Red"},            {0x8c1023, "Dunkelrot", "Dark red"},
    {0xffc0cb, "Rosa", "Light pink"},    {0xff69b4, "Pink", "Pink"},
    {0xff00ff, "Magenta", "Magenta"},    {0x84175e, "Purpur", "Purple"},
    {0x8726ce, "Violett", "Violet"},     {0xc19ae4, "Flieder", "Lilac"},
    {0xdbdcff, "Lavendel", "Lavender"},  {0x182475, "Dunkelblau", "Dark blue"},
    {0x0000ff, "Blau", "Blue"},          {0x4169e1, "Königsblau", "Royal blue"},
    {0x1589eb, "Azurblau", "Azure"},     {0x87ceeb, "Himmelblau", "Sky blue"},
    {0xb7dcf6, "Hellblau", "Light blue"},{0x00ffff, "Cyan", "Cyan"},
    {0x1bc8bd, "Türkis", "Turquoise"},   {0x00747b, "Petrol", "Teal"},
    {0x91f2c4, "Mint", "Mint"},          {0x00512f, "Dunkelgrün", "Dark green"},
    {0x179836, "Grün", "Green"},         {0x00ff00, "Neongrün", "Neon green"},
    {0x96ed85, "Hellgrün", "Light green"},{0xb8ed27, "Limette", "Lime"},
    {0x7d8436, "Olivgrün", "Olive"}
};

const char* name(const Sample& sample) {
  return i18n::currentLanguage() == i18n::Language::German ? sample.de : sample.en;
}

const char* filasName(const FilasColor& sample) {
  switch (i18n::currentLanguage()) {
    case i18n::Language::German: return sample.de;
    case i18n::Language::French: return sample.fr;
    case i18n::Language::English: default: return sample.en;
  }
}
} // namespace

uint8_t colorCount(TagFormat format) {
  if (format == TagFormat::QidiMifareClassic) {
    const uint8_t imported = qidiCfgColorCount();
    return imported ? imported : sizeof(filas) / sizeof(*filas);
  }
  if (format == TagFormat::OpenSpoolNtag) return sizeof(palette) / sizeof(*palette);
  return 0;
}

ColorChoice qidiColorById(uint8_t id) {
  if (!id) return {0, 0, nullptr};
  if (qidiCfgUsingCustom()) {
    if (const auto* imported = qidiCfgColor(id))
      return {id, imported->rgb, nearestColorName(imported->rgb)};
    return {0, 0, nullptr};
  }
  if (id > sizeof(filas) / sizeof(*filas)) return {0, 0, nullptr};
  if (const auto* imported = qidiCfgColor(id))
    return {id, imported->rgb, nearestColorName(imported->rgb)};
  const auto& sample = filas[id - 1];
  return {id, sample.rgb, filasName(sample)};
}

ColorChoice colorChoice(TagFormat format, uint8_t index) {
  if (index >= colorCount(format)) return {0, 0, nullptr};
  if (format == TagFormat::QidiMifareClassic && qidiCfgUsingCustom()) {
    const auto* imported = qidiCfgColorAt(index);
    return imported ? ColorChoice{imported->id, imported->rgb, nearestColorName(imported->rgb)} : ColorChoice{0,0,nullptr};
  }
  if (format == TagFormat::QidiMifareClassic) return qidiColorById(index + 1);
  return {0, palette[index].rgb, name(palette[index])};
}

// Approximate only the caption, leaving the original RGB intact.
const char* nearestColorName(uint32_t rgb) {
  const FilasColor* best = filas;
  uint32_t minimum = UINT32_MAX;
  for (const FilasColor& sample : filas) {
    const int r = int((rgb >> 16) & 255) - int(sample.rgb >> 16);
    const int g = int((rgb >> 8) & 255) - int((sample.rgb >> 8) & 255);
    const int b = int(rgb & 255) - int(sample.rgb & 255);
    const uint32_t distance = r*r + g*g + b*b;
    if (distance < minimum) {
      minimum = distance;
      best = &sample;
    }
  }
  return filasName(*best);
}

} // namespace ui
} // namespace boxrfid
