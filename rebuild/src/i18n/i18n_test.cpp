#include "i18n.h"

#include <cassert>
#include <cstring>

#ifdef BOXRFID_I18N_HOST_TEST
int main() {
  using namespace boxrfid::i18n;
  assert(currentLanguage() == Language::English);
  assert(std::strcmp(tr(Key::TagRead), "Read tag") == 0);

  setLanguage(Language::German);
  assert(std::strcmp(tr(Key::TagRead), "Tag lesen") == 0);
  assert(std::strcmp(tr(Key::TagWrite), "Tag schreiben") == 0);
  assert(std::strcmp(tr(Key::Wifi), "WLAN") == 0);

  const Completeness german = checkCompleteness(Language::German);
  const Completeness english = checkCompleteness(Language::English);
  const Completeness french = checkCompleteness(Language::French);
  assert(german.complete() && german.translated == keyCount());
  assert(english.complete() && english.translated == keyCount());
  assert(french.complete() && french.translated == keyCount());

  setLanguage(Language::English);
  assert(currentLanguage() == Language::English);
  assert(std::strcmp(tr(Key::TagRead), "Read tag") == 0);
  assert(std::strcmp(tr(Key::OverwriteConfirm), "Filament is already loaded. Overwrite anyway?") == 0);

  setLanguage(Language::French);
  assert(currentLanguage() == Language::French);
  assert(std::strcmp(tr(Key::TagRead), "Lire le tag") == 0);

  setLanguage(static_cast<Language>(255));
  assert(currentLanguage() == Language::French);
  assert(std::strcmp(tr(static_cast<Key>(999)), "?") == 0);
  return 0;
}
#endif
