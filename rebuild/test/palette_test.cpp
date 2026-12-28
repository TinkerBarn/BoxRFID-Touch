#include "../src/ui/palette.h"
#include "../src/i18n/i18n.h"

#include <cassert>
#include <cstring>

int main() {
  using namespace boxrfid;
  using namespace boxrfid::ui;
  using namespace boxrfid::i18n;

  assert(colorCount(TagFormat::QidiMifareClassic) == 24);
  setLanguage(Language::German);
  ColorChoice color = qidiColorById(3);
  assert(color.rgb == 0xD9E3ED && std::strcmp(color.name, "Hellblaugrau") == 0);
  assert(std::strcmp(nearestColorName(0xD9E3ED), "Hellblaugrau") == 0);

  setLanguage(Language::English);
  color = qidiColorById(24);
  assert(color.rgb == 0xB87F2B && std::strcmp(color.name, "Ochre") == 0);

  setLanguage(Language::French);
  color = qidiColorById(3);
  assert(color.rgb == 0xD9E3ED && std::strcmp(color.name, "Gris bleuté clair") == 0);
  assert(std::strcmp(nearestColorName(0xD9E3ED), "Gris bleuté clair") == 0);
  return 0;
}
