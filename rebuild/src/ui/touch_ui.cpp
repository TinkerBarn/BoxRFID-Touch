#include "touch_ui.h"
#include "palette.h"
#include "../i18n/i18n.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <algorithm>
#include <libs/qrcode/lv_qrcode.h>

LV_FONT_DECLARE(lv_font_montserrat_ext_14);
LV_FONT_DECLARE(lv_font_montserrat_ext_18);
LV_FONT_DECLARE(box_title);
LV_IMAGE_DECLARE(box_spool);
LV_IMAGE_DECLARE(box_rfid);
LV_IMAGE_DECLARE(box_pencil);
LV_IMAGE_DECLARE(box_database);
LV_IMAGE_DECLARE(box_nozzle);

namespace boxrfid {
namespace ui {
namespace {
using i18n::Key;
using i18n::tr;

constexpr uint32_t ground = 0x080f19;
constexpr uint32_t panel = 0x122334;
constexpr uint32_t line = 0x2a4257;
constexpr uint32_t ink = 0xf1f7ff;
constexpr uint32_t muted = 0xb0c3d6;
constexpr uint32_t mint = 0x72e5d1;
constexpr uint32_t deep = 0x06252c;
constexpr uint32_t amber = 0xffcc79;
constexpr uint32_t problem = 0xff9689;
const lv_font_t* const body = &lv_font_montserrat_ext_14;
const lv_font_t* const heading = &lv_font_montserrat_ext_18;
const lv_font_t* const title = &box_title;
lv_obj_t* wifi = nullptr;
lv_obj_t* popup = nullptr;
lv_obj_t* u1WaitOverlay = nullptr;
lv_obj_t* spoolmanSearchOverlay = nullptr;
lv_obj_t* message = nullptr;
lv_obj_t* retry = nullptr;
lv_obj_t* cancelScan = nullptr;
lv_obj_t* otaOverlay = nullptr;
lv_obj_t* otaScreen = nullptr;
lv_obj_t* beforeOta = nullptr;
lv_obj_t* otaBar = nullptr;
lv_obj_t* otaPercent = nullptr;
lv_obj_t* hotspotOverlay = nullptr;
lv_obj_t* brightnessValueLabel = nullptr;
lv_obj_t* contrastValueLabel = nullptr;
lv_obj_t* settingRoller = nullptr;
Screen settingRollerKind = Screen::DimmingSetup;
Action dispatch = nullptr;

void clicked(lv_event_t* event) {
  if (!dispatch) return;
  const auto target = static_cast<Screen>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  auto* obj = lv_event_get_current_target_obj(event);
  uint8_t index = static_cast<uint8_t>(reinterpret_cast<uintptr_t>(lv_obj_get_user_data(obj)));
  if (target == Screen::SelectSettingValue && settingRoller) {
    index = static_cast<uint8_t>(lv_roller_get_selected(settingRoller));
    if (settingRollerKind == Screen::HideSecondsPicker) index = uint8_t(index + 2);
    else if (settingRollerKind == Screen::DimPercentPicker) {
      static const uint8_t values[] = {5,10,15,20,25,30,40,50,60,70,80,90};
      index = values[index < 12 ? index : 0];
    }
  }
  dispatch(target, index);
}


void sliderChanged(lv_event_t* event) {
  if (!dispatch) return;
  const auto target = static_cast<Screen>(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  const int value = lv_slider_get_value(lv_event_get_current_target_obj(event));
  char text[8]; snprintf(text, sizeof(text), "%d%%", value);
  lv_obj_t* valueLabel = target == Screen::BrightnessChanged ? brightnessValueLabel : contrastValueLabel;
  if (valueLabel) lv_label_set_text(valueLabel, text);
  dispatch(target, static_cast<uint8_t>(value));
}
void sliderReleased(lv_event_t*) { if (dispatch) dispatch(Screen::SaveDisplaySetup, 0); }

// Coordinates are relative to the parent. Reset all default theme padding,
// shadows and border insets so the same 320x240 layout works on every page.
lv_obj_t* surface(lv_obj_t* parent, int x, int y, int w, int h,
                  uint32_t color, int radius = 11) {
  lv_obj_t* obj = lv_obj_create(parent);
  lv_obj_remove_style_all(obj);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(obj, w, h);
  lv_obj_set_pos(obj, x, y);
  lv_obj_set_style_bg_opa(obj, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(obj, lv_color_hex(color), 0);
  lv_obj_set_style_radius(obj, radius, 0);
  return obj;
}

lv_obj_t* action(lv_obj_t* parent, int x, int y, int w, int h, Screen target,
                 bool primary = false, uint8_t index = 0) {
  lv_obj_t* obj = surface(parent, x, y, w, h, primary ? mint : panel);
  lv_obj_set_user_data(obj, reinterpret_cast<void*>(static_cast<uintptr_t>(index)));
  lv_obj_add_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_color(obj, lv_color_hex(primary ? 0x43bfae : 0x284863), LV_STATE_PRESSED);
  lv_obj_add_event_cb(obj, clicked, LV_EVENT_CLICKED,
                      reinterpret_cast<void*>(static_cast<uintptr_t>(target)));
  return obj;
}

// Keep long tag data accessible. Only dynamic values too wide even at 14 px
// pan inside their own row. The page itself never scrolls.
lv_obj_t* label(lv_obj_t* parent, const char* text, int x, int y, int w, int h,
                const lv_font_t* font = body, uint32_t color = ink,
                lv_text_align_t align = LV_TEXT_ALIGN_LEFT, bool wrap = false) {
  lv_obj_t* obj = lv_label_create(parent);
  lv_obj_remove_style_all(obj);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
  bool wide = false;
  if (!wrap) {
    const auto width = [text](const lv_font_t* f) {
      return lv_text_get_width(text, strlen(text), f, 0);
    };
    if (font == title && width(font) > w) font = heading;
    if (font == heading && width(font) > w) font = body;
    wide = width(font) > w;
  }
  lv_obj_set_style_text_font(obj, font, 0);
  lv_obj_set_style_text_color(obj, lv_color_hex(color), 0);
  lv_obj_set_style_text_align(obj, align, 0);
  lv_obj_set_style_text_line_space(obj, wrap ? 2 : 0, 0);
  lv_obj_set_size(obj, w, wrap ? h : font->line_height);
  lv_obj_set_pos(obj, x, wrap ? y : y + (h - font->line_height) / 2);
  lv_label_set_long_mode(obj, wrap ? LV_LABEL_LONG_WRAP :
                         (wide ? LV_LABEL_LONG_SCROLL : LV_LABEL_LONG_CLIP));
  lv_label_set_text(obj, text);
  return obj;
}

void icon(lv_obj_t* parent, const lv_image_dsc_t& image, int x, int y) {
  lv_obj_t* obj = lv_image_create(parent);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(obj, LV_OBJ_FLAG_SCROLLABLE);
  lv_image_set_src(obj, &image);
  lv_obj_set_pos(obj, x, y);
}

lv_obj_t* button(lv_obj_t* parent, const char* text, int x, int y, int w,
            Screen target, bool primary = false) {
  auto* obj = action(parent, x, y, w, 44, target, primary);
  if (target == Screen::CloseTagPopup)
    lv_obj_set_style_bg_color(obj, lv_color_hex(line), 0);
  label(obj, text, 5, 0, w - 10, 44, heading, primary ? deep : ink, LV_TEXT_ALIGN_CENTER);
  return obj;
}

void header(lv_obj_t* root, const char* name, Screen back = Screen::Home) {
  auto* arrow = action(root, 8, 2, 46, 42, back);
  label(arrow, LV_SYMBOL_LEFT, 0, 0, 46, 42, heading, mint, LV_TEXT_ALIGN_CENTER);
  label(root, name, 65, 2, 244, 42, heading);
}

void settingsHeader(lv_obj_t* root, const char* name, Screen previous, Screen next,
                    bool hasNext = true) {
  auto* back = action(root, 8, 2, 42, 42, previous);
  label(back, LV_SYMBOL_LEFT, 0, 0, 42, 42, heading, mint, LV_TEXT_ALIGN_CENTER);
  label(root, name, 56, 2, hasNext ? 208 : 256, 42, heading, ink, LV_TEXT_ALIGN_CENTER);
  if (hasNext) {
    auto* forward = action(root, 270, 2, 42, 42, next);
    label(forward, LV_SYMBOL_RIGHT, 0, 0, 42, 42, heading, mint, LV_TEXT_ALIGN_CENTER);
  }
}

const char* formatName(TagFormat format, OpenSpoolTier tier) {
  if (format == TagFormat::QidiMifareClassic) return tr(Key::QidiTag);
  if (tier == OpenSpoolTier::Extended) return tr(Key::OpenSpoolExtended);
  if (tier == OpenSpoolTier::Standard) return tr(Key::OpenSpoolStandard);
  return tr(Key::OpenSpoolBasic);
}

void home(lv_obj_t* root, const View& view) {
  icon(root, box_rfid, 11, 9);
  label(root, tr(Key::AppName), 43, 0, 112, 42, title);
  auto* setup = action(root, 158, 0, 38, 42, Screen::WifiDetails);
  label(setup, LV_SYMBOL_SETTINGS, 0, 0, 38, 42, heading, mint, LV_TEXT_ALIGN_CENTER);
  wifi = label(root, LV_SYMBOL_WIFI, 210, 0, 28, 42, heading, muted, LV_TEXT_ALIGN_CENTER);
  setWifi(view.wifiConnected);
  auto* reader = surface(root, 247, 9, 64, 24, view.nfcReady ? 0x11342f : 0x452628, 12);
  const uint32_t color = view.nfcReady ? mint : problem;
  surface(reader, 9, 8, 8, 8, color, 4);
  label(reader, view.nfcReady ? "NFC" : "NFC!", 23, 0, 39, 24, body, color);

  auto* scan = action(root, 8, 44, 304, 78, Screen::ToggleAutoRead, view.autoReadEnabled);
  icon(scan, box_spool, 1, 3);
  const uint32_t scanInk = view.autoReadEnabled ? deep : ink;
  label(scan, tr(Key::TagRead), 104, 8, 165, 32, title, scanInk);
  label(scan, tr(view.autoReadEnabled ? Key::AutoReadEnabled : Key::AutoReadDisabled),
        105, 43, 175, 22, body, view.autoReadEnabled ? 0x104746 : muted);
  if (view.autoReadEnabled)
    label(scan, view.nfcReady ? "QIDI / OpenSpool" : tr(Key::CheckNfc),
          105, 59, 165, 18, body, 0x104746);

  auto* write = action(root, 8, 130, 304, 48, Screen::ChooseFormat);
  icon(write, box_pencil, 18, 12);
  label(write, tr(Key::TagWrite), 57, 0, 210, 48, heading);
  label(write, LV_SYMBOL_RIGHT, 276, 0, 22, 48, heading, mint);

  auto* printer = action(root, 8, 186, 148, 46, Screen::U1);
  icon(printer, box_nozzle, 10, 11);
  label(printer, "Snapmaker U1", 38, 0, 106, 46, body, ink);
  auto* stock = action(root, 164, 186, 148, 46, Screen::Spoolman);
  icon(stock, box_database, 16, 11);
  label(stock, tr(Key::Spoolman), 50, 0, 94, 46, body, ink);
}

void readPage(lv_obj_t* root, const View& view) {
  header(root, tr(Key::TagRead));
  auto* canvas = surface(root, 8, 52, 304, 128, panel);
  auto* swatch = surface(canvas, 11, 21, 100, 86, view.nfcReady ? mint : muted);
  icon(swatch, box_spool, 2, 7);
  label(canvas, view.nfcReady ? tr(Key::PlaceTag) : tr(Key::CheckNfc),
        125, 23, 171, 32, title);
  message = label(canvas, "", 126, 62, 165, 60, body, muted, LV_TEXT_ALIGN_LEFT, true);
  status(view.nfcReady ? tr(Key::HoldTagPrompt) : tr(Key::NfcNotFound), !view.nfcReady);
  cancelScan = button(root, tr(view.nfcReady ? Key::Cancel : Key::Back), 8, 188, 304, Screen::Home);
  if (view.nfcReady) {
    retry = button(root, tr(Key::ReadAgain), 8, 188, 304, Screen::ScanAgain, true);
    lv_obj_add_flag(retry, LV_OBJ_FLAG_HIDDEN);
  }
}

void selection(lv_obj_t* root, int y, Key key, const char* value, Screen target,
               const ColorChoice* color = nullptr) {
  auto* row = action(root, 8, y, 304, 42, target);
  label(row, tr(key), 12, 0, 76, 42, body, muted);
  if (color) surface(row, 110, 9, 30, 24, color->rgb, 5);
  label(row, value, color ? 144 : 89, 0, color ? 125 : 180, 42,
        heading, ink, LV_TEXT_ALIGN_RIGHT);
  label(row, LV_SYMBOL_RIGHT, 280, 0, 20, 42, body, mint);
}

void halfSelection(lv_obj_t* root, int x, Key key, const char* value, Screen target) {
  auto* row = action(root, x, 95, 148, 42, target);
  label(row, tr(key), 10, 2, 112, 17, body, muted);
  label(row, value, 10, 19, 112, 21, heading);
  label(row, LV_SYMBOL_RIGHT, 126, 0, 20, 42, body, mint);
}

void writePage(lv_obj_t* root, const View& view) {
  header(root, formatName(view.format,view.tier), Screen::ChooseFormat);
  if (!view.draft) return;
  const TagRecord& d=*view.draft;
  struct Row {Key key; const char* value; Field field; Screen target;};
  Row rows[16]; uint8_t n=0;
  auto add=[&](Key key,const char* value,Field field,Screen target=Screen::EditField){rows[n++]={key,value,field,target};};
  const bool os=view.format==TagFormat::OpenSpoolNtag;
  add(Key::Manufacturer,d.brand,Field::Manufacturer,Screen::ChooseManufacturer);
  add(Key::Material,d.material,Field::Material,Screen::ChooseMaterial);
  add(Key::Color,view.colorCaption,Field::Color,os?Screen::ColorMethods:Screen::ChooseColor);
  if(os && view.tier>=OpenSpoolTier::Standard){
    add(Key::Variant,d.subtype,Field::Variant,Screen::ChooseVariant);
    if(view.fieldMask&1){add(Key::NozzleMinLabel,d.minTemp,Field::NozzleMin);add(Key::NozzleMaxLabel,d.maxTemp,Field::NozzleMax);}
    if(view.fieldMask&2){add(Key::BedMinLabel,d.bedMinTemp,Field::BedMin);add(Key::BedMaxLabel,d.bedMaxTemp,Field::BedMax);}
    if(view.fieldMask&4)add(Key::Alpha,d.alpha,Field::Alpha);
  }
  if(os && view.tier==OpenSpoolTier::Extended){
    if(view.fieldMask&8)add(Key::Weight,d.weight,Field::Weight);
    if(view.fieldMask&16)add(Key::Diameter,d.diameter,Field::Diameter);
    if(view.fieldMask&32)for(int i=0;i<4;i++)add(Key::AdditionalColors,d.additionalColorHex[i],Field(int(Field::Extra1)+i),Screen::ColorMethods);
  }
  uint8_t pages=(n+5)/6, page=view.page<pages?view.page:0;
  uint8_t count=n-page*6; if(count>6)count=6;
  bool cols=count>3;
  for(uint8_t i=0;i<count;i++){
    auto r=rows[page*6+i];int w=cols?148:304;
    auto* row=action(root,8+(cols?156*(i%2):0),48+46*(cols?i/2:i),w,42,r.target,false,uint8_t(r.field));
    char caption[64];
    if(r.field>=Field::Extra1)snprintf(caption,sizeof(caption),"%s %u",tr(r.key),1+unsigned(r.field)-unsigned(Field::Extra1));
    else strlcpy(caption,tr(r.key),sizeof(caption));
    label(row,caption,9,1,w-18,18,body,muted);
    label(row,r.value&&*r.value?r.value:tr(Key::NoValue),9,18,w-18,24,heading);
  }
  int x=8,w=304;
  if(page){auto* a=action(root,x,188,46,44,Screen::WritePage,false,page-1);label(a,LV_SYMBOL_LEFT,0,0,46,44,heading,mint,LV_TEXT_ALIGN_CENTER);x+=52;w-=52;}
  if(page+1<pages){auto* a=action(root,266,188,46,44,Screen::WritePage,false,page+1);label(a,LV_SYMBOL_RIGHT,0,0,46,44,heading,mint,LV_TEXT_ALIGN_CENTER);w-=52;}
  button(root,tr(Key::Preview),x,188,w,Screen::WriteReview,true);
}

void pageArrow(lv_obj_t* root, int x, const char* symbol, int page, int count) {
  const bool enabled = page >= 0 && page < count;
  auto* obj = enabled ? action(root, x, 188, 100, 44, Screen::PickerPage, false, page)
                      : surface(root, x, 188, 100, 44, 0x0d1a26);
  label(obj, symbol, 0, 0, 100, 44, heading, enabled ? mint : line, LV_TEXT_ALIGN_CENTER);
}

void picker(lv_obj_t* root, const View& view, Screen screen) {
  const bool colors = screen == Screen::ChooseColor;
  const bool maker=screen==Screen::ChooseManufacturer;
  const PickerOption* options=maker?view.manufacturers:view.format!=TagFormat::OpenSpoolNtag?nullptr:colors?view.openColors:screen==Screen::ChooseVariant?view.openVariants:view.openMaterials;
  const bool variants = screen == Screen::ChooseVariant;
  header(root, tr(maker ? Key::Manufacturer : colors ? Key::Color : variants ? Key::Variant : Key::Material), Screen::Write);
  label(root, view.format == TagFormat::QidiMifareClassic ? "QIDI" : "OpenSpool",
        198, 2, 110, 42, body, mint, LV_TEXT_ALIGN_RIGHT);
  const auto materials = materialCatalog(view.format);
  const auto subtypes = variantCatalog(view.format, view.tier);
  const uint8_t count = maker?view.manufacturerCount:options?(colors?view.openColorCount:variants?view.openVariantCount:view.openMaterialCount):colors ? colorCount(view.format) : variants ? subtypes.count : materials.count;
  const uint8_t active = maker?view.manufacturerIndex:colors ? view.colorIndex : variants ? view.variantIndex : view.materialIndex;
  const uint8_t pages = (count + kItemsPerPage - 1) / kItemsPerPage;
  const uint8_t page = view.page < pages ? view.page : 0;
  for (uint8_t slot = 0; slot < kItemsPerPage; ++slot) {
    const uint8_t index = page * kItemsPerPage + slot;
    if (index >= count) break;
    const bool selected = index == active;
    auto* row = action(root, 8 + (slot % 2)*156, 49 + (slot / 2)*46, 148, 42,
                       Screen::PickItem, selected, index);
    const char* name;
    if (colors) {
      const auto color = options?ColorChoice{0,options[index].rgb,options[index].name}:colorChoice(view.format, index);
      auto* dot = surface(row, 8, 10, 22, 22, color.rgb, 6);
      lv_obj_set_style_border_width(dot, 1, 0);
      lv_obj_set_style_border_color(dot, lv_color_hex(selected ? deep : muted), 0);
      if (selected) {
        // A contrasting check inside the swatch keeps the full name on one line.
        const uint32_t luma = 299*(color.rgb >> 16) + 587*((color.rgb >> 8) & 255)
                              + 114*(color.rgb & 255);
        label(dot, LV_SYMBOL_OK, 0, 0, 20, 20, body, luma > 135000 ? deep : ink,
              LV_TEXT_ALIGN_CENTER);
      }
      name = color.name;
    } else if(options){name=*options[index].name?options[index].name:tr(Key::NoVariant);
    } else if (variants) {
      name = index ? subtypes.at(index) : tr(Key::NoVariant);
    } else {
      name = materials.items[index].name;
    }
    const int left = colors ? 36 : 10;
    const int width = (selected && !colors ? 124 : 140) - left;
    const bool wrap = lv_text_get_width(name, strlen(name), body, 0) > width;
    label(row, name, left, wrap ? 4 : 0, width, wrap ? 34 : 42,
          colors || wrap ? body : heading, selected ? deep : ink, LV_TEXT_ALIGN_LEFT, wrap);
    if (selected && !colors) label(row, LV_SYMBOL_OK, 126, 0, 20, 42, body, deep);
  }
  pageArrow(root, 8, LV_SYMBOL_LEFT, page - 1, pages);
  pageArrow(root, 212, LV_SYMBOL_RIGHT, page + 1, pages);
  char number[12];
  snprintf(number, sizeof(number), "%d / %d", page + 1, pages);
  label(root, number, 108, 188, 104, 44, heading, muted, LV_TEXT_ALIGN_CENTER);
}

void formats(lv_obj_t* root, const View& view) {
  header(root, tr(Key::TargetFormat), Screen::Home);
  const Screen options[] = {Screen::QidiSelect, Screen::OsBasicSelect,
                            Screen::OsStandardSelect, Screen::OsExtendedSelect};
  for (int i = 0; i < 4; ++i) {
    const auto format = i ? TagFormat::OpenSpoolNtag : TagFormat::QidiMifareClassic;
    const auto tier = static_cast<OpenSpoolTier>(i);
    const bool active = view.format == format && (!i || view.tier == tier);
    auto* choice = action(root, 8, 49 + 47*i, 304, 42, options[i], active);
    label(choice, formatName(format, tier), 15, 0, 248, 42, heading, active ? deep : ink);
    if (active) label(choice, LV_SYMBOL_OK, 267, 0, 26, 42, heading, deep);
  }
}

// Both the write review and scan result use this same filament composition.
// The filled rectangle remains visible around the winding, including black.
void filament(lv_obj_t* parent, int y, const char* brand, const char* material,
              const char* variant, const char* colorText, uint32_t color,
              const char* hex = nullptr) {
  auto* swatch = surface(parent, 12, y, 108, hex ? 72 : 91, color, 12);
  icon(swatch, box_spool, 6, hex ? 0 : 9);
  if (hex) label(parent, hex, 12, y + 73, 108, 19, body, muted, LV_TEXT_ALIGN_CENTER);
  label(parent, *brand ? brand : tr(Key::UnknownBrand), 133, y, 159, 19, body, muted);
  label(parent, *material ? material : tr(Key::UnknownMaterial),
        132, y + 20, 160, 31, title);
  const bool detail = variant && *variant;
  if (detail) label(parent, variant, 133, y + 52, 159, 18, body, muted);
  label(parent, colorText, 133, y + (detail ? 72 : 60), 159, 19, body, ink);
}

void tagFooter(lv_obj_t* card, const char* uid, float remainingWeight) {
  if(remainingWeight>=0) {
    char weight[32]; snprintf(weight,sizeof(weight),"%.0f g",remainingWeight);
    label(card,tr(Key::U1Remaining),132,142,112,19,body,muted);
    label(card,weight,244,142,48,19,body,mint,LV_TEXT_ALIGN_RIGHT);
    surface(card,12,164,280,1,line,0);
    label(card,tr(Key::Uid),12,166,33,18,body,muted);
    label(card,uid && *uid?uid:tr(Key::NoValue),46,166,246,18,body,ink,LV_TEXT_ALIGN_RIGHT);
  } else {
    surface(card,12,142,280,1,line,0);
    label(card,tr(Key::Uid),12,144,33,28,body,muted);
    label(card,uid && *uid?uid:tr(Key::NoValue),46,144,246,28,body,ink,LV_TEXT_ALIGN_RIGHT);
  }
}

char edited[16] = {};
bool editingHex = false;
bool editingId = false;
bool replaceValue = false;
lv_obj_t* editedLabel = nullptr;
lv_obj_t* sample = nullptr;
lv_obj_t* accept = nullptr;
lv_obj_t* cpSquare = nullptr;
lv_obj_t* cpHueBar = nullptr;
lv_obj_t* cpSquareTouch = nullptr;
lv_obj_t* cpHueTouch = nullptr;
lv_obj_t* cpCursor = nullptr;
lv_obj_t* cpHueCursor = nullptr;
uint16_t cpHue = 0;
uint8_t cpSat = 255, cpVal = 255;
bool pickerHexEdit = false;
void pickerHexClicked(lv_event_t* event) {
  pickerHexEdit = true;
  if (dispatch) dispatch(Screen::ColorHex, static_cast<uint8_t>(reinterpret_cast<uintptr_t>(lv_obj_get_user_data(lv_event_get_current_target_obj(event)))));
}
constexpr int cpSquareX = 24, cpSquareY = 52;
constexpr int cpSquareWidth = 150, cpSquareHeight = 94;
constexpr int cpSquareBufferWidth = 120, cpSquareBufferHeight = 80;
constexpr int cpHueX = 24, cpHueY = 154;
constexpr int cpHueWidth = 272, cpHueHeight = 16;
constexpr int cpHueBufferWidth = 148, cpHueBufferHeight = 8;
uint16_t* cpPixelStorage = nullptr;
uint16_t* cpSquarePixels = nullptr;
uint16_t* cpHuePixels = nullptr;

lv_color_t cpColor(uint16_t hue, uint8_t sat, uint8_t val) {
  return lv_color_hsv_to_rgb(hue, uint8_t((uint16_t(sat) * 100) / 255), uint8_t((uint16_t(val) * 100) / 255));
}

void cpUpdateText() {
  lv_color_t c = cpColor(cpHue, cpSat, cpVal);
  const uint32_t rgb = lv_color_to_u32(c);
  snprintf(edited, sizeof(edited), "#%02lX%02lX%02lX",
           static_cast<unsigned long>((rgb >> 16) & 255),
           static_cast<unsigned long>((rgb >> 8) & 255),
           static_cast<unsigned long>(rgb & 255));
  if (editedLabel) lv_label_set_text(editedLabel, edited);
  if (sample) lv_obj_set_style_bg_color(sample, c, 0);
}

void cpRenderSquare() {
  for (int y=0; y<cpSquareBufferHeight; ++y) {
    const uint8_t value = uint8_t(255 - (y * 255 / (cpSquareBufferHeight - 1)));
    for (int x=0; x<cpSquareBufferWidth; ++x) {
      const uint8_t saturation = uint8_t(x * 255 / (cpSquareBufferWidth - 1));
      cpSquarePixels[y * cpSquareBufferWidth + x] = lv_color_to_u16(cpColor(cpHue, saturation, value));
    }
  }
  if (cpSquare) lv_obj_invalidate(cpSquare);
}

void cpRenderHue() {
  for (int x=0; x<cpHueBufferWidth; ++x) {
    const uint16_t color = lv_color_to_u16(cpColor(uint16_t(x * 359 / (cpHueBufferWidth - 1)), 255, 255));
    for (int y=0; y<cpHueBufferHeight; ++y) cpHuePixels[y * cpHueBufferWidth + x] = color;
  }
  if (cpHueBar) lv_obj_invalidate(cpHueBar);
}

void cpPlaceMarkers() {
  if (cpCursor) lv_obj_set_pos(cpCursor, cpSquareX + int(cpSat) * (cpSquareWidth - 1) / 255 - 6,
                                    cpSquareY + (255 - int(cpVal)) * (cpSquareHeight - 1) / 255 - 6);
  if (cpHueCursor) lv_obj_set_pos(cpHueCursor, cpHueX + int(cpHue) * (cpHueWidth - 1) / 359 - 1, cpHueY);
}

void cpPointer(lv_event_t* event) {
  if (lv_event_get_code(event) != LV_EVENT_PRESSED && lv_event_get_code(event) != LV_EVENT_PRESSING) return;
  lv_indev_t* indev = lv_indev_active();
  if (!indev) return;
  lv_point_t point;
  lv_indev_get_point(indev, &point);
  lv_area_t area;
  lv_obj_get_coords(lv_event_get_current_target_obj(event), &area);
  const int width = lv_obj_get_width(lv_event_get_current_target_obj(event));
  if (lv_event_get_current_target_obj(event) == cpSquareTouch) {
    cpSat = uint8_t(std::max(0, std::min(255, (point.x - area.x1) * 255 / std::max(1, width - 1))));
    cpVal = uint8_t(std::max(0, std::min(255, 255 - (point.y - area.y1) * 255 / std::max(1, cpSquareHeight - 1))));
  } else {
    cpHue = uint16_t(std::max(0, std::min(359, (point.x - area.x1) * 359 / std::max(1, width - 1))));
    cpRenderSquare();
  }
  cpUpdateText();
  cpPlaceMarkers();
}

void cpRgbToHsv(uint8_t r, uint8_t g, uint8_t b) {
  const uint8_t high = std::max(r, std::max(g,b)), low = std::min(r, std::min(g,b));
  cpVal = high;
  const uint8_t delta = high - low;
  cpSat = high ? uint8_t(uint16_t(delta) * 255 / high) : 0;
  if (!delta) { cpHue = 0; return; }
  int hue = high == r ? 60 * (int(g)-int(b)) / delta
            : high == g ? 60 * (int(b)-int(r)) / delta + 120
                        : 60 * (int(r)-int(g)) / delta + 240;
  if (hue < 0) hue += 360;
  cpHue = uint16_t(hue % 360);
}

const char* draftColor(const View& view) {
  if (!view.draft) return "";
  if (view.editField >= Field::Extra1)
    return view.draft->additionalColorHex[unsigned(view.editField) - unsigned(Field::Extra1)];
  return view.draft->colorHex;
}

void colorMethods(lv_obj_t* root, const View& view) {
  header(root, tr(Key::Color), Screen::Write);
  const Key keys[] = {Key::ColorList, Key::HexColor, Key::ColorPicker};
  const Screen targets[] = {Screen::ChooseColor, Screen::ColorHex, Screen::ColorPicker};
  for (int i = 0; i < 3; ++i) {
    auto* row = action(root, 8, 48 + 48*i, 304, 44, targets[i], false, uint8_t(view.editField));
    label(row, tr(keys[i]), 12, 0, 245, 44, heading);
    label(row, LV_SYMBOL_RIGHT, 268, 0, 24, 44, heading, mint);
  }
  if (view.editField >= Field::Extra1) {
    edited[0] = 0;
    button(root, tr(Key::CatalogDelete), 8, 192, 304, Screen::ApplyValue);
  }
}

void syncEntry() {
  lv_label_set_text(editedLabel, edited);
  if (!editingHex) return;
  const bool complete = strlen(edited) == 7;
  lv_obj_set_style_bg_color(sample, lv_color_hex(complete ? strtoul(edited+1, nullptr, 16) : line), 0);
  if (complete) lv_obj_remove_state(accept, LV_STATE_DISABLED);
  else lv_obj_add_state(accept, LV_STATE_DISABLED);
}

void keyPressed(lv_event_t* event) {
  const char key = char(reinterpret_cast<uintptr_t>(lv_event_get_user_data(event)));
  size_t used = strlen(edited);
  if (key == '<') {
    if (used > (editingHex ? 1u : 0u)) edited[--used] = 0;
  } else {
    if (replaceValue) used = editingHex ? 1 : 0;
    if (used < (editingHex ? 7u : editingId ? 10u : 3u)) {
      edited[used++] = key;
      edited[used] = 0;
    }
  }
  replaceValue = false;
  syncEntry();
}

void entryKey(lv_obj_t* root, const char* text, int x, int y, int w, int h, char key) {
  auto* item = surface(root, x, y, w, h, panel, 7);
  lv_obj_add_flag(item, LV_OBJ_FLAG_CLICKABLE);
  if (editingId) lv_obj_set_style_bg_color(item, lv_color_hex(line), LV_STATE_PRESSED);
  lv_obj_add_event_cb(item, keyPressed, LV_EVENT_CLICKED, reinterpret_cast<void*>(uintptr_t(key)));
  label(item, text, 0, 0, w, h, heading, ink, LV_TEXT_ALIGN_CENTER);
}

void editPage(lv_obj_t* root, const View& view, bool hex) {
  const TagRecord& d = *view.draft;
  const char* value = "";
  Key name = Key::HexColor;
  editingHex = hex;
  editingId = false;
  replaceValue = true;
  switch (view.editField) {
    case Field::NozzleMin: name=Key::NozzleMinLabel; value=d.minTemp; break;
    case Field::NozzleMax: name=Key::NozzleMaxLabel; value=d.maxTemp; break;
    case Field::BedMin: name=Key::BedMinLabel; value=d.bedMinTemp; break;
    case Field::BedMax: name=Key::BedMaxLabel; value=d.bedMaxTemp; break;
    case Field::Alpha: name=Key::Alpha; value=d.alpha; break;
    case Field::Weight: name=Key::Weight; value=d.weight; break;
    case Field::Diameter: name=Key::Diameter; break;
    default: value=draftColor(view); break;
  }
  char caption[64];
  strlcpy(caption,tr(name),sizeof(caption));
  header(root, caption, hex ? Screen::ColorMethods : Screen::Write);
  if (view.editField==Field::Diameter) {
    for(int i=0;i<2;++i) {
      const char* size=i?"2.85":"1.75";
      auto* item=surface(root,8,56+i*64,304,58,panel);
      lv_obj_add_flag(item,LV_OBJ_FLAG_CLICKABLE);
      lv_obj_add_event_cb(item,[](lv_event_t* e){
        snprintf(edited,sizeof(edited),"%s",static_cast<const char*>(lv_event_get_user_data(e)));
        dispatch(Screen::ApplyValue,0);
      },LV_EVENT_CLICKED,const_cast<char*>(size));
      char units[16]; snprintf(units,sizeof(units),"%s mm",size);
      label(item,units,0,0,304,58,heading,ink,LV_TEXT_ALIGN_CENTER);
    }
    return;
  }
  if(hex && pickerHexEdit) pickerHexEdit=false;
  else if(hex) snprintf(edited,sizeof(edited),"#%.6s",*value=='#'?value+1:value);
  else snprintf(edited,sizeof(edited),"%s",value);
  editedLabel=label(root,edited,12,43,200,30,heading);
  if(hex)sample=surface(root,246,46,62,24,line,5);
  const char* keys=hex?"0123456789ABCDEF":"1234567890";
  const int cols=hex?4:5, step=304/cols;
  const int h=hex?26:48;
  for(unsigned i=0;keys[i];++i){
    char key[2]={keys[i],0};
    entryKey(root,key,8+(i%cols)*step,76+(i/cols)*(h+2),step-2,h,keys[i]);
  }
  entryKey(root,LV_SYMBOL_BACKSPACE,8,190,88,44,'<');
  accept=button(root,hex?LV_SYMBOL_OK:tr(Key::Confirm),104,190,208,Screen::ApplyValue,true);
  syncEntry();
}

void headBadge(lv_obj_t* parent, unsigned head, int x, int y, int size,
               uint32_t color = line) {
  auto* badge = surface(parent, x, y, size, size, color, 8);
  const unsigned brightness = 299*((color>>16)&255) + 587*((color>>8)&255) + 114*(color&255);
  char name[8];
  snprintf(name, sizeof(name), "T%u", head);
  label(badge, name, 0, 0, size, size, body, brightness > 135000 ? deep : ink, LV_TEXT_ALIGN_CENTER);
}

void u1Header(lv_obj_t* root, Key key, Screen back, unsigned head) {
  auto* arrow = action(root, 8, 2, 46, 42, back);
  label(arrow, LV_SYMBOL_LEFT, 0, 0, 46, 42, heading, mint, LV_TEXT_ALIGN_CENTER);
  label(root, tr(key), 63, 2, 202, 42, heading);
  headBadge(root, head, 272, 3, 40, mint);
}

void u1LookupId(lv_obj_t* root, const View& view) {
  editingHex=false; editingId=true; replaceValue=false; edited[0]=0;
  if(view.spoolmanIdLookupFlow) header(root,tr(Key::U1FindById),Screen::Spoolman);
  else u1Header(root,Key::U1FindById,view.u1AssigningTag?Screen::U1TagAssign:Screen::U1HeadActions,view.u1Head);
  auto* field = surface(root, 8, 48, 304, 38, line, 8);
  editedLabel = label(field, edited, 10, 0, 284, 38, heading, mint, LV_TEXT_ALIGN_CENTER);
  const char* keys="1234567890";
  for(unsigned i=0;keys[i];++i){char key[2]={keys[i],0};entryKey(root,key,8+(i%5)*60,90+(i/5)*48,56,44,keys[i]);}
  entryKey(root,LV_SYMBOL_BACKSPACE,8,190,88,44,'<');
  accept=button(root,tr(Key::Confirm),104,190,208,Screen::U1SubmitId,true);
  syncEntry();
}

void colorPicker(lv_obj_t* root,const View& view) {
  header(root,tr(Key::ColorPicker),Screen::ColorMethods);
  const size_t squareBytes = sizeof(uint16_t) * cpSquareBufferWidth * cpSquareBufferHeight;
  const size_t hueBytes = sizeof(uint16_t) * cpHueBufferWidth * cpHueBufferHeight;
  cpPixelStorage = static_cast<uint16_t*>(malloc(squareBytes + hueBytes));
  if (!cpPixelStorage) {
    label(root,tr(Key::QidiMemory),8,84,304,44,body,problem,LV_TEXT_ALIGN_CENTER,true);
    button(root,tr(Key::Back),8,190,304,Screen::ColorMethods);
    return;
  }
  cpSquarePixels = cpPixelStorage;
  cpHuePixels = reinterpret_cast<uint16_t*>(reinterpret_cast<uint8_t*>(cpPixelStorage) + squareBytes);
  const char* hex=draftColor(view);
  const uint32_t rgb=*hex?strtoul(*hex=='#'?hex+1:hex,nullptr,16):0xffffff;
  cpRgbToHsv(uint8_t(rgb>>16),uint8_t(rgb>>8),uint8_t(rgb));
  cpSquare=lv_canvas_create(root);
  lv_canvas_set_buffer(cpSquare,cpSquarePixels,cpSquareBufferWidth,cpSquareBufferHeight,LV_COLOR_FORMAT_RGB565);
  lv_image_set_scale_x(cpSquare, uint32_t(cpSquareWidth * 256 / cpSquareBufferWidth));
  lv_image_set_scale_y(cpSquare, uint32_t(cpSquareHeight * 256 / cpSquareBufferHeight));
  lv_obj_set_pos(cpSquare,cpSquareX+(cpSquareWidth-cpSquareBufferWidth)/2,cpSquareY+(cpSquareHeight-cpSquareBufferHeight)/2);
  cpSquareTouch=lv_obj_create(root);
  lv_obj_remove_style_all(cpSquareTouch);
  lv_obj_set_pos(cpSquareTouch,cpSquareX,cpSquareY);
  lv_obj_set_size(cpSquareTouch,cpSquareWidth,cpSquareHeight);
  lv_obj_add_flag(cpSquareTouch,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(cpSquareTouch,cpPointer,LV_EVENT_PRESSED,nullptr);
  lv_obj_add_event_cb(cpSquareTouch,cpPointer,LV_EVENT_PRESSING,nullptr);
  cpHueBar=lv_canvas_create(root);
  lv_canvas_set_buffer(cpHueBar,cpHuePixels,cpHueBufferWidth,cpHueBufferHeight,LV_COLOR_FORMAT_RGB565);
  lv_image_set_scale_x(cpHueBar, uint32_t(cpHueWidth * 256 / cpHueBufferWidth));
  lv_image_set_scale_y(cpHueBar, uint32_t(cpHueHeight * 256 / cpHueBufferHeight));
  lv_obj_set_pos(cpHueBar,cpHueX+(cpHueWidth-cpHueBufferWidth)/2,cpHueY+(cpHueHeight-cpHueBufferHeight)/2);
  cpHueTouch=lv_obj_create(root);
  lv_obj_remove_style_all(cpHueTouch);
  lv_obj_set_pos(cpHueTouch,cpHueX,cpHueY-4);
  lv_obj_set_size(cpHueTouch,cpHueWidth,cpHueHeight+8);
  lv_obj_add_flag(cpHueTouch,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(cpHueTouch,cpPointer,LV_EVENT_PRESSED,nullptr);
  lv_obj_add_event_cb(cpHueTouch,cpPointer,LV_EVENT_PRESSING,nullptr);
  sample=surface(root,184,52,112,64,0xffffff,8);
  auto* hexField=surface(root,184,122,112,26,panel,5);
  lv_obj_set_user_data(hexField,reinterpret_cast<void*>(static_cast<uintptr_t>(view.editField)));
  lv_obj_add_flag(hexField,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_add_event_cb(hexField,pickerHexClicked,LV_EVENT_CLICKED,nullptr);
  editedLabel=label(hexField,"",0,0,102,26,body,ink,LV_TEXT_ALIGN_CENTER);
  cpCursor=lv_obj_create(root);
  lv_obj_remove_style_all(cpCursor);
  lv_obj_remove_flag(cpCursor,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(cpCursor,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(cpCursor,14,14);
  lv_obj_set_style_bg_opa(cpCursor,LV_OPA_TRANSP,0);
  lv_obj_set_style_border_width(cpCursor,2,0);
  lv_obj_set_style_border_color(cpCursor,lv_color_hex(0xffffff),0);
  lv_obj_set_style_radius(cpCursor,7,0);
  cpHueCursor=lv_obj_create(root);
  lv_obj_remove_style_all(cpHueCursor);
  lv_obj_remove_flag(cpHueCursor,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_remove_flag(cpHueCursor,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_size(cpHueCursor,3,20);
  lv_obj_set_style_bg_color(cpHueCursor,lv_color_hex(0xffffff),0);
  lv_obj_set_style_bg_opa(cpHueCursor,LV_OPA_COVER,0);
  cpRenderSquare();
  cpRenderHue();
  cpUpdateText();
  cpPlaceMarkers();
  button(root,tr(Key::Confirm),8,190,304,Screen::ApplyValue,true);
}

void review(lv_obj_t* root, const View& view) {
  header(root, tr(Key::Preview), Screen::Write);
  auto* canvas = surface(root, 8, 49, 304, 105, panel);
  const TagRecord* record = view.draft && view.draft->format != TagFormat::Unknown
                              ? view.draft : nullptr;
  const auto material = materialCatalog(view.format);
  ColorChoice color = colorChoice(view.format, view.colorIndex);
  const char* brand = formatName(view.format, view.tier);
  const char* materialName = material.count?material.items[0].name:"";
  const char* variant = variantCatalog(view.format, view.tier).at(view.variantIndex);
  const char* colorName = color.name;
  if (record) {
    brand = record->brand;
    if (record->material[0]) materialName = record->material;
    if (record->format == TagFormat::OpenSpoolNtag) {
      variant = record->subtype;
      if (record->colorHex[0]) {
        const char* hex = record->colorHex + (record->colorHex[0] == '#' ? 1 : 0);
        color.rgb = strtoul(hex, nullptr, 16);
        if (strlen(hex) == 8) color.rgb >>= 8;
        colorName = view.colorCaption?view.colorCaption:record->colorHex;
      }
    } else {
      color = qidiColorById(record->qidiColorId);
      colorName = color.name;
      variant = nullptr;
    }
  }
  char hex[8];
  snprintf(hex, sizeof(hex), "#%06lX", static_cast<unsigned long>(color.rgb));
  auto* previewCard = surface(root, 8, 49, 304, 105, panel, 12);
  auto* swatch = surface(previewCard, 9, 9, 92, 87, color.rgb, 11);
  icon(swatch, box_spool, 6, 6);
  label(previewCard, brand, 112, 6, 178, 19, body, mint);
  label(previewCard, materialName, 112, 23, 178, 31, title);
  if (variant && *variant) label(previewCard, variant, 112, 52, 178, 18, body, muted);
  auto* colorChip = surface(previewCard, 112, 75, 178, 22, 0x0b1a27, 8);
  surface(colorChip, 5, 5, 14, 12, color.rgb, 4);
  label(colorChip, colorName && *colorName ? colorName : hex, 25, 0, 147, 22, body, ink);
  message = label(root, tr(Key::OverwriteTag), 8, 158, 304, 34, body,
                  amber, LV_TEXT_ALIGN_CENTER, true);
  button(root, tr(Key::Cancel), 8, 192, 138, Screen::Home);
  button(root, tr(Key::Write), 154, 192, 158, Screen::WriteNow, true);
}

void integration(lv_obj_t* root, const View& view) {
  header(root, tr(Key::U1Toolheads));
  for (uint8_t i = 0; i < 4; ++i) {
    auto* tile = action(root, 8 + (i % 2) * 156, 49 + (i / 2) * 68,
                        148, 62, Screen::U1SelectHead, false, i);
    if (view.integrationBusy) lv_obj_clear_flag(tile, LV_OBJ_FLAG_CLICKABLE);
    headBadge(tile, i, 6, 6, 32, view.u1HeadColorValid[i] ? view.u1HeadColor[i] : line);
    const auto* material = view.u1HeadMaterial[i];
    const auto* vendor = view.u1HeadVendor[i];
    const auto* color = view.u1HeadColorName[i];
    label(tile, material && *material ? material : tr(Key::NoValue), 44, 2, 98, 21, heading);
    label(tile, vendor && *vendor ? vendor : tr(Key::NoValue), 44, 23, 98, 18, body, muted);
    label(tile, color && *color ? color : tr(Key::NoColor), 8, 41, 132, 19, body, mint);
  }
  label(root, view.integrationStatus && *view.integrationStatus ? view.integrationStatus : tr(Key::Unspecified),
        8, 189, 148, 44, body, muted, LV_TEXT_ALIGN_CENTER);
  auto* refresh = button(root, tr(Key::U1Refresh), 164, 189, 148, Screen::IntegrationRefreshU1, !view.integrationBusy);
  if (view.integrationBusy) lv_obj_clear_flag(refresh, LV_OBJ_FLAG_CLICKABLE);
}

void u1HeadActions(lv_obj_t* root, const View& view) {
  const unsigned head = view.u1Head < 4 ? view.u1Head : 0;
  u1Header(root, Key::U1Toolheads, Screen::U1CancelSelection, head);
  const char* vendor = view.u1HeadVendor[head];
  const char* material = view.u1HeadMaterial[head];
  char summary[105];
  snprintf(summary, sizeof(summary), "%s%s%s", vendor ? vendor : "",
           vendor && *vendor && material && *material ? " " : "", material ? material : "");
  auto* card = surface(root, 8, 48, 304, 39, panel);
  headBadge(card, head, 4, 3, 32, view.u1HeadColorValid[head] ? view.u1HeadColor[head] : line);
  label(card, *summary ? summary : tr(Key::NoValue), 40, 0, 254, 39, heading);
  const Key keys[] = {Key::U1FindById, Key::U1FindByMaker, Key::IntegrationSendTag};
  const Screen events[] = {Screen::U1BrowseId, Screen::U1BrowseVendors, Screen::IntegrationSendTag};
  for (uint8_t i = 0; i < 3; ++i) {
    const bool primary = i == 2 && !view.integrationBusy;
    auto* row = action(root, 8, 92 + i * 41, 304, 37, events[i], primary, head);
    if (view.integrationBusy) lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
    label(row, tr(keys[i]), 12, 0, 260, 37, heading, primary ? deep : ink);
    label(row, LV_SYMBOL_RIGHT, 276, 0, 20, 37, body, primary ? deep : mint, LV_TEXT_ALIGN_CENTER);
  }
  if(view.integrationStatus && *view.integrationStatus)
    label(root,view.integrationStatus,8,212,304,26,body,muted,LV_TEXT_ALIGN_CENTER);
}

void u1TagAssign(lv_obj_t* root, const View& view) {
  u1Header(root, Key::AssignTag, Screen::IntegrationTagConfirm, view.integrationTargetHead);
  const Key labels[] = {Key::U1FindById, Key::U1FindByMaker, Key::SendWithoutLink};
  const Screen targets[] = {Screen::U1BrowseId, Screen::U1BrowseVendors, Screen::U1SendUnlinked};
  for (uint8_t i = 0; i < 3; ++i) {
    auto* row = action(root, 8, 49 + i * 46, 304, 42, targets[i]);
    label(row, tr(labels[i]), 10, 0, 264, 42, heading, ink);
    label(row, LV_SYMBOL_RIGHT, 276, 0, 20, 42, body, mint, LV_TEXT_ALIGN_CENTER);
  }
  button(root,tr(Key::Cancel),8,188,304,Screen::IntegrationCancelTag);
}

void u1Browse(lv_obj_t* root, const View& view, bool spoolman = false) {
  const bool inSpoolman = spoolman || view.spoolmanBrowseFlow;
  const Key titleKey=view.u1BrowseKind==0?Key::Manufacturer:view.u1BrowseKind==1?Key::U1SelectMaterial:Key::U1SelectColor;
  const Screen backTarget = view.u1BrowseKind == 0
      ? (inSpoolman ? Screen::Home : (view.u1AssigningTag ? Screen::U1TagAssign : Screen::U1HeadActions))
      : (view.u1BrowseKind == 1 ? Screen::U1BrowseVendors : Screen::U1BrowseMaterials);
  if (inSpoolman) header(root, tr(titleKey), backTarget);
  else u1Header(root, titleKey, backTarget, view.u1Head);
  const uint8_t count=view.u1BrowseCount<6?view.u1BrowseCount:6;
  if(view.u1BrowseKind==2) {
    auto* list=lv_obj_create(root);lv_obj_set_pos(list,8,48);lv_obj_set_size(list,304,137);lv_obj_set_scroll_dir(list,LV_DIR_VER);lv_obj_set_scrollbar_mode(list,LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_bg_opa(list,LV_OPA_TRANSP,0);lv_obj_set_style_border_width(list,0,0);lv_obj_set_style_pad_all(list,0,0);lv_obj_set_style_pad_row(list,4,0);
    for(uint8_t i=0;i<count;i++) {auto* row=action(list,0,i*38,286,34,Screen::U1PickEntry,false,i);if(view.integrationBusy)lv_obj_clear_flag(row,LV_OBJ_FLAG_CLICKABLE);
      surface(row,7,5,24,24,view.u1BrowseColors[i]&0xffffff,5);label(row,view.u1BrowseLabels[i],38,0,240,34,body,ink);}
  } else
  for(uint8_t i=0;i<count;i++) {
    auto* row=action(root,8+(i%2)*156,49+(i/2)*45,148,41,Screen::U1PickEntry,false,i);
    if(view.integrationBusy)lv_obj_clear_flag(row,LV_OBJ_FLAG_CLICKABLE);
    const int left=view.u1BrowseKind==2?36:20;
    if(view.u1BrowseKind==2)surface(row,6,7,26,27,view.u1BrowseColors[i]&0xffffff,6);
    else label(row, LV_SYMBOL_RIGHT, 4, 0, 14, 41, body, mint, LV_TEXT_ALIGN_CENTER);
    label(row,view.u1BrowseLabels[i]&&*view.u1BrowseLabels[i]?view.u1BrowseLabels[i]:tr(Key::NoValue),left,0,140-left,41,heading,ink);
  }
  if(!count)label(root,view.integrationStatus&&*view.integrationStatus?view.integrationStatus:tr(Key::NoSpools),12,95,296,40,body,muted,LV_TEXT_ALIGN_CENTER,true);
  auto* back=action(root,8,191,inSpoolman?48:80,41,Screen::U1BrowsePrev);
  auto* next=action(root,inSpoolman?264:232,191,inSpoolman?48:80,41,Screen::U1BrowseNext);
  if(!view.u1BrowsePage||view.integrationBusy)lv_obj_clear_flag(back,LV_OBJ_FLAG_CLICKABLE);
  if(!view.u1BrowseHasNext||view.integrationBusy)lv_obj_clear_flag(next,LV_OBJ_FLAG_CLICKABLE);
  label(back,LV_SYMBOL_LEFT,0,0,inSpoolman?48:80,41,heading,view.u1BrowsePage?mint:line,LV_TEXT_ALIGN_CENTER);
  label(next,LV_SYMBOL_RIGHT,0,0,inSpoolman?48:80,41,heading,view.u1BrowseHasNext?mint:line,LV_TEXT_ALIGN_CENTER);
  if(inSpoolman) {
    auto* add=action(root,80,191,160,41,Screen::U1BrowseId,true);
    if(view.integrationBusy)lv_obj_clear_flag(add,LV_OBJ_FLAG_CLICKABLE);
    label(add,tr(Key::SpoolmanSearchId),6,0,148,41,body,deep,LV_TEXT_ALIGN_CENTER);
    return;
  }
  char page[12];snprintf(page,sizeof(page),"%u",unsigned(view.u1BrowsePage)+1);
  if(count && view.integrationStatus && *view.integrationStatus)
    label(root,view.integrationStatus,92,191,136,41,body,muted,LV_TEXT_ALIGN_CENTER);
  else label(root,page,92,191,136,41,heading,mint,LV_TEXT_ALIGN_CENTER);
}

void spoolmanDetail(lv_obj_t* root,const View& view) {
  header(root,tr(Key::IntegrationSpoolDetails),view.u1SpoolDetailBack);
  auto* card=surface(root,8,48,304,126,panel,12);
  if(view.u1SelectedColorValid)surface(card,10,12,54,54,view.u1SelectedColor&0xffffff,8);
  label(card,view.u1SelectedLabel?view.u1SelectedLabel:tr(Key::NoValue),view.u1SelectedColorValid?74:12,8,view.u1SelectedColorValid?218:280,58,heading,ink,LV_TEXT_ALIGN_LEFT,true);
  label(card,tr(Key::U1Remaining),12,82,140,26,body,muted);
  label(card,view.u1SelectedWeight&&*view.u1SelectedWeight?view.u1SelectedWeight:tr(Key::NoValue),152,82,138,26,heading,mint,LV_TEXT_ALIGN_RIGHT);
  if(view.integrationStatus&&*view.integrationStatus)label(card,view.integrationStatus,10,104,284,18,body,amber,LV_TEXT_ALIGN_CENTER);
  const char* icons[]={"i",LV_SYMBOL_UPLOAD,LV_SYMBOL_PLUS,LV_SYMBOL_TRASH};
  const Screen events[]={Screen::SpoolmanInfo,Screen::IntegrationSpoolToU1,Screen::SpoolmanAssignTag,Screen::SpoolmanDeleteTags};
  lv_obj_t* deleteButton=nullptr;
  for(uint8_t i=0;i<4;i++){auto* b=action(root,8+i*62,181,56,48,events[i],i==1);if(i==3)deleteButton=b;label(b,icons[i],0,0,56,48,heading,i==1?deep:mint,LV_TEXT_ALIGN_CENTER);}
  if(deleteButton&&!view.spoolmanHasTags){lv_obj_clear_flag(deleteButton,LV_OBJ_FLAG_CLICKABLE);lv_obj_add_state(deleteButton,LV_STATE_DISABLED);lv_obj_set_style_bg_color(deleteButton,lv_color_hex(line),LV_STATE_DISABLED);}
  auto* cancel=action(root,256,181,56,48,Screen::SpoolmanCancelDetail);label(cancel,LV_SYMBOL_CLOSE,0,0,56,48,heading,ink,LV_TEXT_ALIGN_CENTER);
}

void spoolmanInfo(lv_obj_t* root,const View& view) {
  header(root,tr(Key::IntegrationSpoolDetails),Screen::SpoolmanDetail);
  auto* card=surface(root,8,49,304,132,panel,12);
  label(card,view.u1SelectedLabel?view.u1SelectedLabel:tr(Key::NoValue),12,8,280,52,heading,ink,LV_TEXT_ALIGN_LEFT,true);
  label(card,tr(Key::Uid),12,66,280,22,body,muted);
  label(card,view.spoolmanTagUids&&*view.spoolmanTagUids?view.spoolmanTagUids:tr(Key::NoValue),12,90,280,34,body,ink,LV_TEXT_ALIGN_LEFT,true);
  button(root,tr(Key::Back),8,188,304,Screen::SpoolmanDetail);
}

void spoolmanDeleteConfirm(lv_obj_t* root,const View& view) {
  auto* overlay=surface(root,0,0,320,240,ground,0);
  lv_obj_set_style_bg_opa(overlay,LV_OPA_80,0);
  auto* card=surface(overlay,12,8,296,224,panel,14);
  lv_obj_set_style_border_width(card,1,0);
  lv_obj_set_style_border_color(card,lv_color_hex(line),0);
  auto* badge=surface(card,12,10,36,36,0x11342f,9);
  icon(badge,box_database,7,7);
  label(card,tr(Key::SpoolmanDeleteTagsTitle),58,6,226,46,heading,mint,LV_TEXT_ALIGN_LEFT,true);
  surface(card,12,55,270,1,line,0);
  label(card,tr(Key::SpoolmanDeleteTagsPrompt),12,59,270,22,body,muted,LV_TEXT_ALIGN_LEFT,true);

  auto* uidList=surface(card,12,86,272,74,0x0b1621,8);
  lv_obj_add_flag(uidList,LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_scroll_dir(uidList,LV_DIR_VER);
  lv_obj_set_scrollbar_mode(uidList,LV_SCROLLBAR_MODE_AUTO);
  lv_obj_set_style_pad_all(uidList,4,0);
  lv_obj_set_style_pad_row(uidList,0,0);
  char values[160];
  strlcpy(values,view.spoolmanTagUids?view.spoolmanTagUids:"",sizeof(values));
  char* state=nullptr;
  uint8_t row=0;
  for(char* uid=strtok_r(values,",",&state);uid && row<17;uid=strtok_r(nullptr,",",&state),++row) {
    while(*uid==' ' || *uid=='\t')++uid;
    char* end=uid+strlen(uid);
    while(end>uid && (end[-1]==' ' || end[-1]=='\t'))*--end=0;
    if(*uid)label(uidList,uid,4,row*20,250,20,body,ink);
  }

  auto* cancel=button(card,tr(Key::Cancel),12,168,131,Screen::SpoolmanDetail);
  lv_obj_set_style_bg_color(cancel,lv_color_hex(line),0);
  lv_obj_set_style_border_width(cancel,1,0);
  lv_obj_set_style_border_color(cancel,lv_color_hex(muted),0);
  auto* remove=button(card,tr(Key::SpoolmanRemoveTags),151,168,133,Screen::SpoolmanConfirmDeleteTags,true);
  lv_obj_set_style_bg_color(remove,lv_color_hex(amber),0);
  lv_obj_set_style_bg_color(remove,lv_color_hex(0xd59a42),LV_STATE_PRESSED);
}

void spoolmanLinkConfirm(lv_obj_t* root, const View& view) {
  const bool owned = view.spoolmanUidOwnerFound;
  const char* owner = view.spoolmanOwnerLabel;
  const bool hasStatus = view.integrationStatus && *view.integrationStatus;
  // Moving an existing UID uses the same compact modal card as tag deletion.
  // Keep the selected spool visible behind it so the destination stays clear.
  if (owned && !view.spoolmanUidOwnerIsTarget) {
    spoolmanDetail(root, view);
    auto* overlay = surface(root, 0, 0, 320, 240, ground, 0);
    lv_obj_set_style_bg_opa(overlay, LV_OPA_80, 0);
    auto* card = surface(overlay, 10, 8, 300, 224, panel, 14);
    lv_obj_set_style_border_width(card, 1, 0);
    lv_obj_set_style_border_color(card, lv_color_hex(line), 0);
    auto* badge = surface(card, 12, 9, 36, 36, 0x11342f, 9);
    icon(badge, box_database, 7, 7);
    label(card, tr(Key::SpoolmanUidMoveTitle), 58, 6, 230, 24, heading, mint, LV_TEXT_ALIGN_LEFT, true);
    label(card, view.readUid && *view.readUid ? view.readUid : tr(Key::NoValue),
          58, 29, 230, 22, body, ink, LV_TEXT_ALIGN_LEFT);
    surface(card, 12, 55, 276, 1, line, 0);
    label(card, tr(Key::SpoolmanUidMovePrompt), 14, 61, 272, 38, body, amber, LV_TEXT_ALIGN_LEFT, true);

    auto* source = surface(card, 12, 103, 276, 23, 0x0b1621, 7);
    label(source, owner && *owner ? owner : tr(Key::NoValue), 8, 0, 260, 23, body, ink, LV_TEXT_ALIGN_LEFT, true);
    auto* target = surface(card, 12, 130, 276, 23, 0x11342f, 7);
    char spool[120];
    strlcpy(spool, view.u1SelectedLabel && *view.u1SelectedLabel ? view.u1SelectedLabel : tr(Key::NoValue), sizeof(spool));
    for (char* p = spool; *p; ++p) if (*p == '\n') *p = ' ';
    label(target, spool, 8, 0, 260, 23, body, mint, LV_TEXT_ALIGN_LEFT, true);
    if (hasStatus) label(card, view.integrationStatus, 12, 155, 276, 14, body, amber, LV_TEXT_ALIGN_CENTER, true);

    auto* cancel = action(card, 12, 176, 132, 36, Screen::SpoolmanCancelLink);
    label(cancel, tr(Key::Cancel), 5, 0, 122, 36, heading, ink, LV_TEXT_ALIGN_CENTER);
    lv_obj_set_style_border_width(cancel, 1, 0);
    lv_obj_set_style_border_color(cancel, lv_color_hex(line), 0);
    auto* move = action(card, 152, 176, 136, 36, Screen::SpoolmanConfirmLink, true);
    label(move, tr(Key::SpoolmanMoveUid), 5, 0, 126, 36, heading, deep, LV_TEXT_ALIGN_CENTER);
    if (view.integrationBusy) {
      lv_obj_clear_flag(cancel, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_clear_flag(move, LV_OBJ_FLAG_CLICKABLE);
    }
    return;
  }
  header(root, tr(Key::LinkTag), Screen::SpoolmanCancelLink);
  // Owner labels begin with the Spoolman ID followed by the spool name.
  const bool same = owned && owner && owner[0] == '#' && view.selectedSpoolId > 0 &&
                    strtol(owner + 1, nullptr, 10) == view.selectedSpoolId;
  const bool moving = owned && !same;
  auto* card = surface(root, 8, 46, 304, 118, panel, 12);
  label(card, tr(Key::Uid), 10, 2, 38, 20, body, muted);
  label(card, view.readUid && *view.readUid ? view.readUid : tr(Key::NoValue),
        48, 2, 246, 20, body, ink, LV_TEXT_ALIGN_RIGHT);
  if (moving) {
    label(card, owner && *owner ? owner : tr(Key::NoValue), 10, 22, 284, 19, body, muted);
    label(card, tr(Key::SpoolmanUidMovePrompt), 10, 41, 284, 20, body, amber);
  } else {
    label(card, tr(same ? Key::SpoolmanUidSamePrompt : Key::SpoolmanUidFreePrompt),
          8, 23, 288, 38, body, ink, LV_TEXT_ALIGN_LEFT, true);
  }

  auto* target = surface(card, 6, 63, 292, 50, 0x11342f, 8);
  if (view.u1SelectedColorValid)
    surface(target, 7, 9, 32, 32, view.u1SelectedColor & 0xffffff, 6);
  else
    label(target, LV_SYMBOL_RIGHT, 7, 0, 32, 50, heading, mint, LV_TEXT_ALIGN_CENTER);
  // Keep the ID and vendor separate from material and color, even for long names.
  char spool[120];
  strlcpy(spool, view.u1SelectedLabel && *view.u1SelectedLabel ? view.u1SelectedLabel : tr(Key::NoValue), sizeof(spool));
  char* detail = strchr(spool, '\n');
  if (detail) *detail++ = 0;
  label(target, spool, 46, 0, 238, detail ? 26 : 50, heading, mint);
  if (detail) label(target, detail, 46, 26, 238, 21, body, ink);
  if (hasStatus)
    label(root, view.integrationStatus, 8, 164, 304, 19, body, amber, LV_TEXT_ALIGN_CENTER);
  auto* cancel = button(root, tr(Key::Cancel), 8, 183, 146, Screen::SpoolmanCancelLink);
  auto* confirm = button(root, tr(Key::LinkTag), 162, 183, 150, Screen::SpoolmanConfirmLink, true);
  if (view.integrationBusy) {
    lv_obj_clear_flag(cancel, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(confirm, LV_OBJ_FLAG_CLICKABLE);
  }
}

void u1SpoolDetail(lv_obj_t* root, const View& view) {
  u1Header(root,view.u1AssigningTag ? Key::LinkTag : Key::IntegrationChooseSpool,view.u1SpoolDetailBack,view.u1Head);
  auto* card=surface(root,8,49,304,132,panel,12);
  if(view.u1SelectedColorValid) {
    auto* swatch=surface(card,10,8,36,44,view.u1SelectedColor & 0xFFFFFF,6);
    lv_obj_set_style_border_width(swatch,1,0);
    lv_obj_set_style_border_color(swatch,lv_color_hex(muted),0);
  }
  label(card,view.u1SelectedLabel&&*view.u1SelectedLabel?view.u1SelectedLabel:tr(Key::NoValue),view.u1SelectedColorValid?54:10,5,view.u1SelectedColorValid?240:284,53,heading,ink,LV_TEXT_ALIGN_LEFT,true);
  surface(card,10,58,284,1,line,0);
  label(card,tr(Key::U1Remaining),10,62,120,25,body,muted);
  label(card,view.u1SelectedWeight&&*view.u1SelectedWeight?view.u1SelectedWeight:tr(Key::NoValue),134,62,160,25,heading,mint,LV_TEXT_ALIGN_RIGHT);
  if(view.integrationStatus && *view.integrationStatus)
    label(card,view.integrationStatus,10,90,284,40,body,amber,LV_TEXT_ALIGN_CENTER,true);
  button(root,tr(Key::Cancel),8,188,144,Screen::U1CancelSelection);
  auto* confirm=button(root,tr(view.u1AssigningTag?Key::LinkTag:Key::IntegrationAssign),160,188,152,Screen::U1ConfirmSpool,true);
  if(view.integrationBusy || view.selectedSpoolId <= 0 || !view.u1SelectedLabel || !*view.u1SelectedLabel) {
    lv_obj_clear_flag(confirm,LV_OBJ_FLAG_CLICKABLE);
    lv_obj_add_state(confirm,LV_STATE_DISABLED);
    lv_obj_set_style_bg_color(confirm,lv_color_hex(muted),LV_STATE_DISABLED);
  }
}

void integrationTagConfirm(lv_obj_t* root, const View& view) {
  auto* card = surface(root, 8, 6, 304, 228, panel, 15);
  auto* back=action(card,8,8,40,34,Screen::IntegrationCancelTag);
  lv_obj_set_style_bg_color(back,lv_color_hex(0x284863),0);
  lv_obj_set_style_border_width(back,1,0);lv_obj_set_style_border_color(back,lv_color_hex(line),0);
  label(back,LV_SYMBOL_LEFT,0,0,40,34,heading,mint,LV_TEXT_ALIGN_CENTER);
  char foundTitle[64];
  if (view.displaySpoolId > 0)
    snprintf(foundTitle, sizeof(foundTitle), "%s #%d", tr(Key::Spoolman), view.displaySpoolId);
  else strlcpy(foundTitle, tr(Key::FoundTag), sizeof(foundTitle));
  label(card, foundTitle, 54, 4, 198, 40, heading, ink, LV_TEXT_ALIGN_CENTER);
  headBadge(card, view.integrationTargetHead, 258, 5, 36, mint);
  const TagRecord* tag = view.displayRecord ? view.displayRecord : view.readRecord;
  const TagRecord* original = view.readRecord;
  uint32_t color = line;
  const char* colorName = tr(Key::NoColor);
  if (tag) {
    if (view.displayRecord && tag->colorHex[0]) {
      const char* hex=tag->colorHex+(tag->colorHex[0]=='#');
      color=strtoul(hex,nullptr,16);if(strlen(hex)==8)color>>=8;
      colorName=nearestColorName(color);
    } else if (tag->format == TagFormat::QidiMifareClassic && tag->qidiColorId) {
      const auto choice=qidiColorById(tag->qidiColorId);
      if(choice.name && *choice.name){color=choice.rgb;colorName=choice.name;}
    } else if (tag->colorHex[0]) {
      const char* hex=tag->colorHex+(tag->colorHex[0]=='#');
      color=strtoul(hex,nullptr,16);if(strlen(hex)==8)color>>=8;
      colorName=nearestColorName(color);
    }
  }
  filament(card,48,tag?tag->brand:"",tag?tag->material:"",
           tag && (view.displayRecord || (original && original->format!=TagFormat::QidiMifareClassic))?tag->subtype:nullptr,colorName,color);
  tagFooter(card,view.readUid,view.remainingWeight);
  auto* discard = action(card, 4, 184, 122, 42, Screen::IntegrationDiscardTag);
  auto* refresh = action(card, 130, 184, 50, 42, Screen::U1StartFreshTagRead);
  auto* send = action(card, 184, 184, 116, 42, Screen::IntegrationConfirmTag, true);
  for (auto* item : {discard, refresh}) {
    lv_obj_set_style_border_width(item, 1, 0);
    lv_obj_set_style_border_color(item, lv_color_hex(line), 0);
  }
  lv_obj_set_style_bg_color(refresh, lv_color_hex(0x284863), 0);
  label(discard, tr(Key::DiscardTag), 3, 0, 116, 42, body, ink, LV_TEXT_ALIGN_CENTER);
  label(refresh, LV_SYMBOL_REFRESH, 0, 0, 50, 42, heading, mint, LV_TEXT_ALIGN_CENTER);
  label(send, tr(Key::IntegrationTagSend), 3, 0, 110, 42, body, deep, LV_TEXT_ALIGN_CENTER);
  if (view.integrationBusy) {
    lv_obj_clear_flag(discard, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(refresh, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_clear_flag(send, LV_OBJ_FLAG_CLICKABLE);
  }
}

void wifiDetails(lv_obj_t* root, const View& view) {
  settingsHeader(root, tr(Key::WifiDetails), Screen::Home, Screen::DisplaySetup);
  auto* card = surface(root, 8, 52, 304, 126, panel);
  label(card, tr(Key::Wifi), 12, 8, 88, 24, body, muted);
  label(card, view.wifiSsid && *view.wifiSsid ? view.wifiSsid : tr(Key::Unspecified),
        108, 8, 184, 24, heading);
  label(card, tr(Key::Reception), 12, 43, 88, 24, body, muted);
  char rssi[24];
  snprintf(rssi, sizeof(rssi), view.wifiConnected ? "%d dBm" : tr(Key::NoValue), view.wifiRssi);
  label(card, rssi, 108, 43, 184, 24, heading, view.wifiConnected ? mint : muted);
  label(card, tr(Key::IpAddress), 12, 78, 88, 24, body, muted);
  label(card, view.wifiIp && *view.wifiIp ? view.wifiIp : tr(Key::Unspecified),
        108, 78, 184, 24, heading);
  button(root, tr(Key::WifiReconnect), 8, 188, 148, Screen::ReconnectWifi);
  button(root, tr(view.hotspotActive ? Key::HotspotDetails : Key::HotspotStart),
         164, 188, 148, Screen::Hotspot, true);
}

void displaySetup(lv_obj_t* root, const View& view) {
  settingsHeader(root, "Display", Screen::WifiDetails, Screen::DimmingSetup);
  auto* card = surface(root, 8, 52, 304, 126, panel);
  const auto lang = i18n::currentLanguage();
  const char* brightness = lang == i18n::Language::German ? "Helligkeit" : lang == i18n::Language::French ? "Luminosité" : "Brightness";
  const char* contrast = lang == i18n::Language::German ? "Kontrast" : lang == i18n::Language::French ? "Contraste" : "Contrast";
  label(card, brightness, 12, 8, 160, 24, body, muted);
  char value[12]; snprintf(value, sizeof(value), "%u%%", view.brightness);
  brightnessValueLabel = label(card, value, 226, 5, 62, 24, heading, ink, LV_TEXT_ALIGN_RIGHT);
  auto* brightnessSlider = lv_slider_create(card);
  lv_obj_set_size(brightnessSlider, 240, 18); lv_obj_set_pos(brightnessSlider, 30, 31);
  lv_slider_set_range(brightnessSlider, 10, 100); lv_slider_set_value(brightnessSlider, view.brightness, LV_ANIM_OFF);
  lv_obj_set_style_height(brightnessSlider, 7, LV_PART_MAIN); lv_obj_set_style_radius(brightnessSlider, 5, LV_PART_MAIN);
  lv_obj_set_style_bg_color(brightnessSlider, lv_color_hex(line), LV_PART_MAIN);
  lv_obj_set_style_bg_color(brightnessSlider, lv_color_hex(mint), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(brightnessSlider, lv_color_hex(ink), LV_PART_KNOB);
  lv_obj_set_style_border_width(brightnessSlider, 2, LV_PART_KNOB);
  lv_obj_set_style_border_color(brightnessSlider, lv_color_hex(mint), LV_PART_KNOB);
  lv_obj_add_event_cb(brightnessSlider, sliderChanged, LV_EVENT_VALUE_CHANGED,
                      reinterpret_cast<void*>(static_cast<uintptr_t>(Screen::BrightnessChanged)));
  lv_obj_add_event_cb(brightnessSlider, sliderReleased, LV_EVENT_RELEASED, nullptr);

  label(card, contrast, 12, 60, 160, 24, body, muted);
  snprintf(value, sizeof(value), "%u%%", view.contrast);
  contrastValueLabel = label(card, value, 226, 57, 62, 24, heading, ink, LV_TEXT_ALIGN_RIGHT);
  auto* contrastSlider = lv_slider_create(card);
  lv_obj_set_size(contrastSlider, 240, 18); lv_obj_set_pos(contrastSlider, 30, 83);
  lv_slider_set_range(contrastSlider, 10, 100); lv_slider_set_value(contrastSlider, view.contrast, LV_ANIM_OFF);
  lv_obj_set_style_height(contrastSlider, 7, LV_PART_MAIN); lv_obj_set_style_radius(contrastSlider, 5, LV_PART_MAIN);
  lv_obj_set_style_bg_color(contrastSlider, lv_color_hex(line), LV_PART_MAIN);
  lv_obj_set_style_bg_color(contrastSlider, lv_color_hex(mint), LV_PART_INDICATOR);
  lv_obj_set_style_bg_color(contrastSlider, lv_color_hex(ink), LV_PART_KNOB);
  lv_obj_set_style_border_width(contrastSlider, 2, LV_PART_KNOB);
  lv_obj_set_style_border_color(contrastSlider, lv_color_hex(mint), LV_PART_KNOB);
  lv_obj_add_event_cb(contrastSlider, sliderChanged, LV_EVENT_VALUE_CHANGED,
                      reinterpret_cast<void*>(static_cast<uintptr_t>(Screen::ContrastChanged)));
  lv_obj_add_event_cb(contrastSlider, sliderReleased, LV_EVENT_RELEASED, nullptr);
  button(root, lang == i18n::Language::German ? "Standard" : lang == i18n::Language::French ? "Défaut" : "Default", 8, 188, 142, Screen::ResetDisplay);
  button(root, tr(Key::Confirm), 158, 188, 154, Screen::Home, true);
}

const char* timeoutLabel(uint8_t choice) {
  static const char* const values[] = {"10 s", "20 s", "30 s", "1 min", "2 min", "5 min", "10 min", nullptr};
  return choice < 7 ? values[choice] : tr(Key::Never);
}

void dimmingSetup(lv_obj_t* root, const View& view) {
  settingsHeader(root, tr(Key::Dimming), Screen::DisplaySetup, Screen::TagInfoSetup);
  auto* toggle = action(root, 8, 52, 304, 42, Screen::ToggleDimming, view.dimEnabled);
  label(toggle, tr(Key::DimmingEnabled), 12, 0, 184, 42, heading, view.dimEnabled ? deep : ink);
  const auto lang = i18n::currentLanguage();
  const char* state = lang == i18n::Language::German ? (view.dimEnabled ? "EIN" : "AUS")
                    : lang == i18n::Language::French ? (view.dimEnabled ? "ACTIVÉ" : "DÉSACTIVÉ")
                                                     : (view.dimEnabled ? "ON" : "OFF");
  label(toggle, state,
        196, 0, 96, 42, body, view.dimEnabled ? deep : muted, LV_TEXT_ALIGN_RIGHT);
  auto row = [&](int y, Key title, const char* value, Screen event, bool enabled) {
    auto* obj = action(root, 8, y, 304, 48, event, false);
    if (!enabled) {
      lv_obj_clear_flag(obj, LV_OBJ_FLAG_CLICKABLE);
      lv_obj_set_style_bg_color(obj, lv_color_hex(0x0d1a26), 0);
    }
    label(obj, tr(title), 12, 0, 178, 48, body, enabled ? ink : muted);
    label(obj, value, 190, 0, 88, 48, heading, enabled ? mint : muted, LV_TEXT_ALIGN_RIGHT);
    if (enabled) label(obj, LV_SYMBOL_RIGHT, 282, 0, 20, 48, body, mint, LV_TEXT_ALIGN_CENTER);
  };
  row(102, Key::DimAfter, timeoutLabel(view.dimTimeoutChoice), Screen::DimTimeoutPicker, view.dimEnabled);
  char percent[8]; snprintf(percent, sizeof(percent), "%u%%", view.dimPercent);
  row(154, Key::DimmedBrightness, percent, Screen::DimPercentPicker, view.dimEnabled);
}

void tagInfoSetup(lv_obj_t* root, const View& view) {
  settingsHeader(root, tr(Key::TagInformation), Screen::DimmingSetup, Screen::WebSettings);
  auto* toggle = action(root, 8, 56, 304, 48, Screen::ToggleHideTag, view.tagHideEnabled);
  label(toggle, tr(Key::HideReadTag), 12, 0, 180, 48, heading,
        view.tagHideEnabled ? deep : ink);
  const auto lang = i18n::currentLanguage();
  const char* state = lang == i18n::Language::German ? (view.tagHideEnabled ? "EIN" : "AUS")
                    : lang == i18n::Language::French ? (view.tagHideEnabled ? "ACTIVÉ" : "DÉSACTIVÉ")
                                                     : (view.tagHideEnabled ? "ON" : "OFF");
  label(toggle, state,
        192, 0, 100, 48, body, view.tagHideEnabled ? deep : muted, LV_TEXT_ALIGN_RIGHT);
  auto* row = action(root, 8, 116, 304, 52, Screen::HideSecondsPicker);
  const bool enabled = view.tagHideEnabled;
  if (!enabled) {
    lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE);
    lv_obj_set_style_bg_color(row, lv_color_hex(0x0d1a26), 0);
  }
  label(row, tr(Key::HideAfter), 12, 0, 172, 52, body, enabled ? ink : muted);
  char seconds[12];
  snprintf(seconds, sizeof(seconds), "%u s", view.tagHideSeconds);
  label(row, seconds, 184, 0, 104, 52, heading, enabled ? mint : muted, LV_TEXT_ALIGN_RIGHT);
  if (enabled) label(row, LV_SYMBOL_RIGHT, 288, 0, 16, 52, body, mint, LV_TEXT_ALIGN_CENTER);
}

void webSettings(lv_obj_t* root, const View& view) {
  settingsHeader(root, tr(Key::WebSettings), Screen::TagInfoSetup, Screen::Version);
  label(root, tr(Key::MoreSettings), 12, 48, 296, 40, body, muted, LV_TEXT_ALIGN_CENTER, true);
  char settingsUrl[48];
  if (view.wifiIp && *view.wifiIp)
    snprintf(settingsUrl, sizeof(settingsUrl), "http://%s", view.wifiIp);
  else
    strlcpy(settingsUrl, tr(Key::Unspecified), sizeof(settingsUrl));
  label(root, settingsUrl, 8, 90, 304, 20, heading, ink, LV_TEXT_ALIGN_CENTER);
  if (view.wifiIp && *view.wifiIp) {
    auto* qr = lv_qrcode_create(root);
    lv_qrcode_set_size(qr, 96);
    lv_qrcode_set_dark_color(qr, lv_color_black());
    lv_qrcode_set_light_color(qr, lv_color_white());
    lv_obj_set_pos(qr, 112, 116);
    lv_qrcode_update(qr, settingsUrl, strlen(settingsUrl));
  } else {
    label(root, tr(Key::Unspecified), 8, 132, 304, 20, body, muted, LV_TEXT_ALIGN_CENTER);
  }
}

void version(lv_obj_t* root) {
#ifndef BOXRFID_VERSION
#define BOXRFID_VERSION "dev"
#endif
  char title[32];
  snprintf(title, sizeof(title), "%s %s", tr(Key::Version), BOXRFID_VERSION);
  settingsHeader(root, title, Screen::WebSettings, Screen::Home, false);
  label(root, "BoxRFID by Tinkerbarn", 8, 49, 304, 20, heading, ink, LV_TEXT_ALIGN_CENTER);
  label(root, tr(Key::SupportOnKofi), 8, 72, 304, 18, body, mint, LV_TEXT_ALIGN_CENTER);
  label(root, "ko-fi.com/Tinkerbarn", 8, 90, 304, 18, body, ink, LV_TEXT_ALIGN_CENTER);
  auto* qr = lv_qrcode_create(root);
  lv_qrcode_set_size(qr, 82);
  lv_qrcode_set_dark_color(qr, lv_color_black());
  lv_qrcode_set_light_color(qr, lv_color_white());
  lv_obj_set_pos(qr, 119, 110);
  lv_qrcode_update(qr, "https://ko-fi.com/Tinkerbarn",
                   sizeof("https://ko-fi.com/Tinkerbarn") - 1);
  label(root, "github.com/TinkerBarn/BoxRFID-Touch", 8, 197, 304, 18, body, muted,
        LV_TEXT_ALIGN_CENTER);
}

void settingPicker(lv_obj_t* root, const View& view, Screen page) {
  Screen parent = page == Screen::HideSecondsPicker ? Screen::TagInfoSetup : Screen::DimmingSetup;
  Key titleKey = page == Screen::DimTimeoutPicker ? Key::DimAfter
               : page == Screen::DimPercentPicker ? Key::DimmedBrightness : Key::HideAfter;
  header(root, tr(titleKey), parent);
  char options[256] = {};
  uint8_t selected = 0;
  if (page == Screen::DimTimeoutPicker) {
    strlcpy(options, "10 s\n20 s\n30 s\n1 min\n2 min\n5 min\n10 min", sizeof(options));
    selected = view.dimTimeoutChoice < 7 ? view.dimTimeoutChoice : 2;
  } else if (page == Screen::DimPercentPicker) {
    static const uint8_t values[] = {5,10,15,20,25,30,40,50,60,70,80,90};
    char* out = options; size_t left = sizeof(options);
    for (uint8_t i=0;i<12;i++) {
      int used = snprintf(out, left, i ? "\n%u%%" : "%u%%", values[i]);
      if (used < 0 || size_t(used) >= left) break;
      out += used; left -= size_t(used);
      if (values[i] == view.dimPercent) selected = i;
    }
  } else {
    char* out = options; size_t left = sizeof(options);
    for (uint8_t value=2; value<=30; ++value) {
      int used = snprintf(out, left, value == 2 ? "%u s" : "\n%u s", value);
      if (used < 0 || size_t(used) >= left) break;
      out += used; left -= size_t(used);
      if (value == view.tagHideSeconds) selected = value - 2;
    }
  }
  settingRoller = lv_roller_create(root);
  settingRollerKind = page;
  lv_roller_set_options(settingRoller, options, LV_ROLLER_MODE_NORMAL);
  lv_roller_set_visible_row_count(settingRoller, 5);
  lv_obj_set_size(settingRoller, 240, 126); lv_obj_set_pos(settingRoller, 40, 50);
  lv_obj_set_style_bg_color(settingRoller, lv_color_hex(panel), LV_PART_MAIN);
  lv_obj_set_style_text_color(settingRoller, lv_color_hex(ink), LV_PART_MAIN);
  lv_obj_set_style_text_font(settingRoller, heading, LV_PART_MAIN);
  lv_obj_set_style_bg_color(settingRoller, lv_color_hex(0x173b4a), LV_PART_SELECTED);
  lv_obj_set_style_text_color(settingRoller, lv_color_hex(mint), LV_PART_SELECTED);
  lv_roller_set_selected(settingRoller, selected, LV_ANIM_OFF);
  button(root, tr(Key::Cancel), 8, 188, 148, parent);
  button(root, tr(Key::Confirm), 164, 188, 148, Screen::SelectSettingValue, true);
}

void details(lv_obj_t* root, const View& view) {
  const TagRecord* r = view.readRecord;
  if (!r) { header(root, tr(Key::TagDetails), Screen::BackToTagPopup); return; }
  header(root, r->format == TagFormat::QidiMifareClassic ? "QIDI Tag" : formatName(r->format, r->openSpoolTier), Screen::BackToTagPopup);
  char base[5][96] = {}, technical[5][96] = {}, extras[5][96] = {};
  uint8_t baseCount = 0, technicalCount = 0, extraCount = 0;
  auto add = [](char rows[][96], uint8_t& count, const char* text) {
    if (text && *text && count < 5) { strlcpy(rows[count], text, 96); ++count; }
  };
  if (r->format == TagFormat::QidiMifareClassic) {
    if (r->brand[0]) { snprintf(base[baseCount++], 96, "%s: %.40s", tr(Key::Manufacturer), r->brand); }
    if (r->material[0]) { snprintf(base[baseCount++], 96, "%s: %.40s", tr(Key::Material), r->material); }
    const auto qidiColor = qidiColorById(r->qidiColorId);
    char qidiHex[8]; snprintf(qidiHex, sizeof(qidiHex), "#%06lX", static_cast<unsigned long>(qidiColor.rgb));
    if (qidiColor.name) snprintf(base[baseCount++], 96, "%s: %s", tr(Key::Color), qidiHex);
    snprintf(technical[technicalCount++], 96, "%s: %u", tr(Key::ManufacturerId), r->qidiManufacturerId);
    snprintf(technical[technicalCount++], 96, "%s: %u", tr(Key::MaterialId), r->qidiMaterialId);
    snprintf(technical[technicalCount++], 96, "%s: %u", tr(Key::ColorId), r->qidiColorId);
    if (r->qidiNozzleMax) { snprintf(technical[technicalCount++], 96, "%s: %u-%u °C", tr(Key::Nozzle), r->qidiNozzleMin, r->qidiNozzleMax); }
    if (r->qidiBoxMax) { snprintf(technical[technicalCount++], 96, "%s: %u-%u °C", tr(Key::DryBox), r->qidiBoxMin, r->qidiBoxMax); }
  } else {
    char line[96];
    if (r->brand[0]) { snprintf(line, sizeof(line), "%s: %.40s", tr(Key::Manufacturer), r->brand); add(base, baseCount, line); }
    if (r->material[0]) { snprintf(line, sizeof(line), "%s: %.40s", tr(Key::Material), r->material); add(base, baseCount, line); }
    if (r->subtype[0]) { snprintf(line, sizeof(line), "%s: %.40s", tr(Key::Variant), r->subtype); add(base, baseCount, line); }
    if (r->colorHex[0]) { snprintf(line, sizeof(line), "%s: %.10s", tr(Key::Color), r->colorHex); add(base, baseCount, line); }
    if (r->alpha[0]) { snprintf(line, sizeof(line), "%s: %.8s", tr(Key::Alpha), r->alpha); add(base, baseCount, line); }
    if (r->minTemp[0] || r->maxTemp[0]) { snprintf(line, sizeof(line), "%s: %.8s-%.8s °C", tr(Key::Nozzle), r->minTemp, r->maxTemp); add(technical, technicalCount, line); }
    if (r->bedMinTemp[0] || r->bedMaxTemp[0]) { snprintf(line, sizeof(line), "%s: %.8s-%.8s °C", tr(Key::Bed), r->bedMinTemp, r->bedMaxTemp); add(technical, technicalCount, line); }
    if (r->weight[0]) { snprintf(line, sizeof(line), "%s: %.10s g", tr(Key::Weight), r->weight); add(technical, technicalCount, line); }
    if (r->diameter[0]) { snprintf(line, sizeof(line), "%s: %.8s mm", tr(Key::Diameter), r->diameter); add(technical, technicalCount, line); }
    for (uint8_t i = 0; i < r->additionalColorCount && i < 5; ++i) { snprintf(line, sizeof(line), "%u. %s", i + 1, r->additionalColorHex[i]); add(extras, extraCount, line); }
  }
  const uint8_t groupCount = 1 + (technicalCount ? 1 : 0) + (extraCount ? 1 : 0);
  uint8_t group = 0;
  const char (*rows)[96] = base; uint8_t rowCount = baseCount;
  if (view.detailsPage > 0) {
    if (technicalCount && view.detailsPage == 1) { group=1; rows=technical; rowCount=technicalCount; }
    else if (extraCount && view.detailsPage == (technicalCount ? 2 : 1)) { group=extraCount ? (technicalCount ? 2 : 1) : 0; rows=extras; rowCount=extraCount; }
  }
  (void)group;
  auto* card = surface(root, 8, 49, 304, 133, panel);
  for (uint8_t i = 0; i < rowCount; ++i) {
    const int rowY = 5 + i*25;
    auto* row = surface(card, 8, rowY, 288, 23, (i & 1) ? 0x142b3b : 0x102536, 6);
    const char* separator = strchr(rows[i], ':');
    if (separator) {
      char name[32]; size_t n = std::min<size_t>(sizeof(name)-1, separator-rows[i]);
      memcpy(name, rows[i], n); name[n] = 0;
      label(row, name, 8, 0, 88, 23, body, muted);
      if (!strcmp(name, tr(Key::Color))) {
        const char* raw = separator + 1; while (*raw == ' ') ++raw;
        uint32_t rgb = 0;
        const char* colorName = nullptr;
        if (r->format == TagFormat::QidiMifareClassic) {
          const auto qidiColor = qidiColorById(r->qidiColorId); rgb = qidiColor.rgb; colorName = qidiColor.name;
        } else {
          rgb = strtoul(raw + (*raw == '#'), nullptr, 16);
          if (strlen(raw) == 9) rgb >>= 8;
          colorName = nearestColorName(rgb);
        }
        surface(row, 101, 4, 17, 15, rgb, 4);
        label(row, colorName ? colorName : tr(Key::NoColor), 124, 0, 150, 23, heading, ink);
      } else label(row, separator+1, 96, 0, 184, 23, heading, ink);
    } else label(row, rows[i], 8, 0, 272, 23, heading, ink);
  }
  auto* previous = action(root, 8, 188, 58, 44, Screen::DetailsPage, false, view.detailsPage ? view.detailsPage - 1 : 0);
  label(previous, LV_SYMBOL_LEFT, 0, 0, 58, 44, heading, view.detailsPage ? mint : line, LV_TEXT_ALIGN_CENTER);
  char pageText[12]; snprintf(pageText, sizeof(pageText), "%u / %u", view.detailsPage + 1, groupCount);
  label(root, pageText, 70, 188, 76, 44, body, muted, LV_TEXT_ALIGN_CENTER);
  if (view.rawEnabled) button(root, "{}", 151, 188, 48, Screen::RawTagData);
  auto* next = action(root, 254, 188, 58, 44, Screen::DetailsPage, false,
                      view.detailsPage + 1 < groupCount ? view.detailsPage + 1 : view.detailsPage);
  label(next, LV_SYMBOL_RIGHT, 0, 0, 58, 44, heading,
        view.detailsPage + 1 < groupCount ? mint : line, LV_TEXT_ALIGN_CENTER);
}

void rawDetails(lv_obj_t* root, const View& view) {
  header(root, tr(Key::RawTagData), Screen::TagDetails);
  lv_obj_t* box = lv_textarea_create(root);
  lv_obj_set_size(box, 304, 132); lv_obj_set_pos(box, 8, 49);
  lv_textarea_set_one_line(box, false); lv_textarea_set_text(box, view.rawJson ? view.rawJson : "{}");
  lv_obj_set_style_text_font(box, body, 0); lv_obj_set_style_bg_color(box, lv_color_hex(panel), 0);
  lv_obj_set_style_text_color(box, lv_color_hex(ink), 0); lv_obj_set_style_border_color(box, lv_color_hex(line), 0);
  button(root, tr(Key::Back), 8, 188, 304, Screen::TagDetails);
}
} // namespace

void show(Screen page, const View& view, Action actionHandler) {
  dispatch = actionHandler;
  popup = wifi = message = retry = cancelScan = hotspotOverlay = u1WaitOverlay = spoolmanSearchOverlay = nullptr;
  brightnessValueLabel = contrastValueLabel = nullptr;
  settingRoller = nullptr;
  auto* root = lv_screen_active();
  lv_obj_clean(root);
  free(cpPixelStorage); cpPixelStorage = nullptr;
  cpSquarePixels = cpHuePixels = nullptr;
  cpSquare = cpHueBar = cpSquareTouch = cpHueTouch = nullptr;
  cpCursor = cpHueCursor = nullptr;
  lv_obj_remove_style_all(root);
  lv_obj_remove_flag(root, LV_OBJ_FLAG_SCROLLABLE);
  lv_obj_set_style_bg_opa(root, LV_OPA_COVER, 0);
  lv_obj_set_style_bg_color(root, lv_color_hex(ground), 0);
  switch (page) {
    case Screen::Home: home(root, view); break;
    case Screen::Read: readPage(root, view); break;
    case Screen::Write: writePage(root, view); break;
    case Screen::ChooseFormat: formats(root, view); break;
    case Screen::ChooseMaterial:
    case Screen::ChooseManufacturer:
    case Screen::ChooseColor:
    case Screen::ChooseVariant: picker(root, view, page); break;
    case Screen::ColorMethods: colorMethods(root, view); break;
    case Screen::ColorHex:
    case Screen::EditField: if (view.draft) editPage(root, view, page == Screen::ColorHex); break;
    case Screen::ColorPicker: colorPicker(root, view); break;
    case Screen::WriteReview: review(root, view); break;
    case Screen::U1: integration(root, view); break;
    case Screen::U1HeadActions: u1HeadActions(root, view); break;
    case Screen::U1TagAssign: u1TagAssign(root, view); break;
    case Screen::U1Browse: u1Browse(root, view); break;
    case Screen::U1LookupId: u1LookupId(root, view); break;
    case Screen::U1SpoolDetail: u1SpoolDetail(root, view); break;
    case Screen::Spoolman: u1Browse(root,view,true); break;
    case Screen::SpoolmanDetail: spoolmanDetail(root,view); break;
    case Screen::SpoolmanInfo: spoolmanInfo(root,view); break;
    case Screen::SpoolmanConfirmDeleteTags: spoolmanDeleteConfirm(root,view); break;
    case Screen::SpoolmanLinkConfirm: spoolmanLinkConfirm(root,view); break;
    case Screen::IntegrationTagConfirm: integrationTagConfirm(root, view); break;
    case Screen::WifiDetails: wifiDetails(root, view); break;
    case Screen::DisplaySetup: displaySetup(root, view); break;
    case Screen::DimmingSetup: dimmingSetup(root, view); break;
    case Screen::TagInfoSetup: tagInfoSetup(root, view); break;
    case Screen::WebSettings: webSettings(root, view); break;
    case Screen::Version: version(root); break;
    case Screen::DimTimeoutPicker:
    case Screen::DimPercentPicker:
    case Screen::HideSecondsPicker: settingPicker(root, view, page); break;
    case Screen::TagDetails: details(root, view); break;
    case Screen::RawTagData: rawDetails(root, view); break;
    default: break;
  }
}

const char* editValue() { return edited; }

void showWriteSuccess() {
  auto* overlay = surface(lv_screen_active(), 0, 0, 320, 240, ground, 0);
  lv_obj_add_flag(overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_opa(overlay, LV_OPA_80, 0);
  auto* card = surface(overlay, 12, 42, 296, 156, panel, 14);
  auto* badge = surface(card, 123, 10, 50, 50, mint, 25);
  label(badge, LV_SYMBOL_OK, 0, 0, 50, 50, heading, deep, LV_TEXT_ALIGN_CENTER);
  label(card, tr(Key::TagCreated), 8, 62, 280, 32, heading, ink, LV_TEXT_ALIGN_CENTER);
  button(card, tr(Key::Cancel), 18, 102, 260, Screen::Home);
  lv_obj_delete_delayed(overlay, 3000);
}

void showWriteValidationError(const char* text) {
  auto* toast = surface(lv_screen_active(), 8, 166, 304, 60, 0x4a2228, 10);
  lv_obj_set_style_border_width(toast, 1, 0);
  lv_obj_set_style_border_color(toast, lv_color_hex(problem), 0);
  label(toast, text ? text : "", 8, 4, 288, 52, body, ink, LV_TEXT_ALIGN_CENTER, true);
  lv_obj_delete_delayed(toast, 2500);
}

void setWifi(bool connected) {
  if (wifi) lv_obj_set_style_text_color(wifi, lv_color_hex(connected ? mint : 0x60748a), 0);
}

void status(const char* text, bool error) {
  if (!message) return;
  if (error && retry) {
    lv_obj_add_flag(cancelScan, LV_OBJ_FLAG_HIDDEN);
    lv_obj_remove_flag(retry, LV_OBJ_FLAG_HIDDEN);
  }
  lv_obj_set_style_text_color(message, lv_color_hex(error ? problem : muted), 0);
  lv_label_set_text(message, text);
}

void closeResult() {
  if (popup) lv_obj_delete(popup);
  popup = nullptr;
}

void closeSpoolmanSearching() {
  if(spoolmanSearchOverlay)lv_obj_delete(spoolmanSearchOverlay);
  spoolmanSearchOverlay=nullptr;
}

static lv_obj_t* spoolmanDialog(Key key) {
  const bool searching = key == Key::SpoolmanSearching;
  const int height = searching ? 190 : 176;
  auto* overlay = surface(lv_screen_active(), 0, 0, 320, 240, ground, 0);
  lv_obj_add_flag(overlay, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_opa(overlay, LV_OPA_80, 0);
  auto* card = surface(overlay, 12, (240 - height) / 2, 296, height, panel, 14);
  lv_obj_set_style_border_width(card, 1, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(line), 0);
  auto* badge = surface(card, 14, 10, 40, 40, 0x11342f, 10);
  icon(badge, box_database, 8, 8);
  label(card, tr(Key::Spoolman), 66, 10, 172, 40, heading, mint);
  if (!searching) {
    auto* warning = surface(card, 244, 13, 34, 34, amber, 17);
    label(warning, LV_SYMBOL_CLOSE, 0, 0, 34, 34, heading, deep, LV_TEXT_ALIGN_CENTER);
  }
  surface(card, 14, 60, 266, 1, line, 0);
  auto* messageLabel = label(card, tr(key), 0, 0, 270, LV_SIZE_CONTENT, heading, ink,
                             LV_TEXT_ALIGN_CENTER, true);
  lv_obj_align(messageLabel, LV_ALIGN_TOP_MID, 0, 72);
  if (searching) {
    auto* cancel = button(card, tr(Key::Cancel), 12, 132, 270, Screen::CancelSpoolmanLookup);
    lv_obj_set_style_bg_color(cancel, lv_color_hex(line), 0);
    lv_obj_set_style_border_width(cancel, 1, 0);
    lv_obj_set_style_border_color(cancel, lv_color_hex(muted), 0);
    lv_obj_set_style_bg_color(cancel, lv_color_hex(0x35607a), LV_STATE_PRESSED);
  }
  return overlay;
}

void showSpoolmanSearching() {
  closeSpoolmanSearching();
  spoolmanSearchOverlay = spoolmanDialog(Key::SpoolmanSearching);
}

static void spoolmanNotice(Key key) {
  lv_obj_delete_delayed(spoolmanDialog(key), 3000);
}
void showSpoolmanNotFound(){spoolmanNotice(Key::SpoolmanTagNotFound);}
void showSpoolIdNotFound(){spoolmanNotice(Key::SpoolIdNotFound);}
void showSpoolmanUidAlreadyAssigned(){spoolmanNotice(Key::SpoolmanUidAlreadyAssigned);}
void showSpoolmanLookupError(bool ambiguous){spoolmanNotice(ambiguous?Key::SpoolmanTagAmbiguous:Key::SpoolmanLookupError);}

void closeU1TagWait() {
  if (u1WaitOverlay) lv_obj_delete(u1WaitOverlay);
  u1WaitOverlay = nullptr;
}

void showU1TagWait(bool nfcReady) {
  closeU1TagWait();
  u1WaitOverlay=surface(lv_screen_active(),0,0,320,240,ground,0);
  lv_obj_add_flag(u1WaitOverlay,LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_opa(u1WaitOverlay,LV_OPA_80,0);
  auto* card = surface(u1WaitOverlay, 8, 24, 304, 192, panel, 14);
  auto* badge = surface(card, 122, 14, 60, 60, nfcReady ? 0x11342f : 0x452628, 30);
  icon(badge, box_rfid, 18, 18);
  label(card, tr(nfcReady ? Key::PlaceTag : Key::NfcNotFound), 8, 80, 288, 44,
        heading, nfcReady ? mint : amber, LV_TEXT_ALIGN_CENTER);
  auto* cancel = button(card, tr(Key::Cancel), 12, 136, 280, Screen::CancelU1TagScan);
  lv_obj_set_style_bg_color(cancel, lv_color_hex(line), 0);
}

void otaStart() {
  otaClose();
  beforeOta = lv_screen_active();
  otaScreen = lv_obj_create(nullptr);
  lv_obj_remove_style_all(otaScreen);
  lv_obj_set_size(otaScreen, 320, 240);
  lv_obj_set_style_bg_color(otaScreen, lv_color_hex(ground), 0);
  lv_obj_set_style_bg_opa(otaScreen, LV_OPA_COVER, 0);
  otaOverlay = surface(otaScreen, 14, 54, 292, 132, panel, 14);
  lv_obj_set_style_border_width(otaOverlay, 2, 0);
  lv_obj_set_style_border_color(otaOverlay, lv_color_hex(mint), 0);
  lv_screen_load(otaScreen);
  auto* card = otaOverlay;
  label(card, tr(Key::Firmware), 14, 10, 264, 28, heading, ink, LV_TEXT_ALIGN_CENTER);
  label(card, tr(Key::UploadingFirmware), 14, 43, 264, 22, body, muted, LV_TEXT_ALIGN_CENTER);
  otaBar = lv_bar_create(card);
  lv_obj_set_size(otaBar, 256, 18); lv_obj_set_pos(otaBar, 18, 75);
  lv_bar_set_range(otaBar, 0, 100); lv_bar_set_value(otaBar, 0, LV_ANIM_OFF);
  lv_obj_set_style_bg_color(otaBar, lv_color_hex(line), LV_PART_MAIN);
  lv_obj_set_style_bg_opa(otaBar, LV_OPA_COVER, LV_PART_MAIN);
  lv_obj_set_style_radius(otaBar, 9, LV_PART_MAIN);
  lv_obj_set_style_bg_color(otaBar, lv_color_hex(mint), LV_PART_INDICATOR);
  lv_obj_set_style_bg_opa(otaBar, LV_OPA_COVER, LV_PART_INDICATOR);
  lv_obj_set_style_radius(otaBar, 9, LV_PART_INDICATOR);
  otaPercent = label(card, "0 %", 18, 98, 256, 22, body, mint, LV_TEXT_ALIGN_CENTER);
}

void otaSetProgress(uint8_t percent) {
  if (otaBar) lv_bar_set_value(otaBar, percent, LV_ANIM_OFF);
  if (otaPercent) {
    char text[8]; snprintf(text, sizeof(text), "%u %%", percent);
    lv_label_set_text(otaPercent, text);
  }
}

void otaClose() {
  if (beforeOta && lv_screen_active()==otaScreen) lv_screen_load(beforeOta);
  beforeOta = nullptr;
  if (otaScreen) lv_obj_delete(otaScreen);
  otaOverlay = otaBar = otaPercent = nullptr;
  otaScreen = nullptr;
}

void showHotspot(const char* ssid, const char* password, const char* url) {
  if (hotspotOverlay) lv_obj_delete(hotspotOverlay);
  hotspotOverlay = surface(lv_screen_active(), 0, 0, 320, 240, ground, 0);
  lv_obj_add_flag(hotspotOverlay, LV_OBJ_FLAG_CLICKABLE);
  auto* card = surface(hotspotOverlay, 8, 10, 304, 220, panel, 15);
  lv_obj_set_style_border_width(card, 2, 0);
  lv_obj_set_style_border_color(card, lv_color_hex(mint), 0);
  label(card, tr(Key::SetupWifi), 12, 10, 276, 27, heading, ink, LV_TEXT_ALIGN_CENTER);
  if (!url) {
    label(card, tr(Key::HotspotFailed), 12, 72, 276, 32, body, problem, LV_TEXT_ALIGN_CENTER);
  } else {
    char line[80];
    snprintf(line, sizeof(line), "%s: %s", tr(Key::Wifi), ssid);
    label(card, line, 16, 49, 268, 24, body, ink);
    snprintf(line, sizeof(line), "%s: %s", tr(Key::Password), password);
    label(card, line, 16, 81, 268, 24, body, ink);
    label(card, url, 16, 117, 268, 24, heading, mint);
  }
  button(card, tr(Key::Close), 12, 160, 276, Screen::Home, true);
}

void closeHotspot() { if (hotspotOverlay) lv_obj_delete(hotspotOverlay); hotspotOverlay = nullptr; }

void result(const TagRecord& record, const char* uid, const char* colorName,
            uint32_t color, bool detailsEnabled, const TagRecord* displayRecord,
            float remainingWeight) {
  closeResult();
  popup = surface(lv_screen_active(), 0, 0, 320, 240, ground, 0);
  lv_obj_add_flag(popup, LV_OBJ_FLAG_CLICKABLE);
  lv_obj_set_style_bg_opa(popup, LV_OPA_80, 0);
  auto* card = surface(popup, 8, 6, 304, 228, panel, 15);
  auto* tick = surface(card, 12, 10, 23, 23, mint, 12);
  label(tick, LV_SYMBOL_OK, 0, 0, 23, 23, body, deep, LV_TEXT_ALIGN_CENTER);
  label(card, tr(Key::FoundTag), 43, 6, 124, 31, heading);
  const bool qidi = record.format == TagFormat::QidiMifareClassic;
  label(card, qidi ? "QIDI" : "OpenSpool", 170, 6, 122, 31, body, mint, LV_TEXT_ALIGN_RIGHT);
  const TagRecord& shown=displayRecord?*displayRecord:record;
  const char* value=nullptr;
  if(displayRecord && shown.colorHex[0]) {
    const char* hex=shown.colorHex+(shown.colorHex[0]=='#');
    color=strtoul(hex,nullptr,16);if(strlen(hex)==8)color>>=8;
    // The original tag's color name may differ from the Spoolman color.
    value=nearestColorName(color);
  } else value=qidi ? (record.qidiColorId ? colorName : nullptr)
                    : (record.colorHex[0] ? nearestColorName(color) : nullptr);
  if (!value || !*value) {
    color = line;
    value = tr(Key::NoColor);
  }
  filament(card, 42, shown.brand, shown.material, displayRecord || !qidi ? shown.subtype : nullptr, value, color);
  tagFooter(card,uid,remainingWeight);
  if (detailsEnabled) {
    button(card, tr(Key::Cancel), 6, 174, 122, Screen::CloseTagPopup);
    auto* info = action(card, 132, 174, 42, 44, Screen::TagDetails);
    auto* infoBadge = surface(info, 9, 10, 24, 24, mint, 12);
    label(infoBadge, "i", 0, 0, 24, 24, heading, deep, LV_TEXT_ALIGN_CENTER);
    button(card, tr(Key::U1Button), 178, 174, 42, Screen::TagToU1);
    button(card, LV_SYMBOL_COPY, 224, 174, 74, Screen::CopyTag, true);
  } else {
    button(card, tr(Key::Cancel), 6, 174, 132, Screen::CloseTagPopup);
    button(card, tr(Key::U1Button), 142, 174, 54, Screen::TagToU1);
    button(card, LV_SYMBOL_COPY, 200, 174, 98, Screen::CopyTag, true);
  }
}

} // namespace ui
} // namespace boxrfid
