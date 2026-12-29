#pragma once

#include <lvgl.h>
#include "../model/tag_record.h"

namespace boxrfid {
namespace ui {

enum class Screen : uintptr_t {
  Home, Read, Write, WriteReview, ChooseFormat, U1, Spoolman,
  QidiSelect, OsBasicSelect, OsStandardSelect, OsExtendedSelect,
  ChooseMaterial, ChooseColor, ChooseVariant, ChooseManufacturer, PickerPage, PickItem,
  WriteNow, ScanAgain, CloseTagPopup, ToggleAutoRead, CopyTag,
  TagDetails, RawTagData, DetailsPage, WifiDetails, Hotspot, BackToTagPopup
  , DisplaySetup, BrightnessDown, BrightnessUp, ContrastDown, ContrastUp, ResetDisplay,
  BrightnessChanged, ContrastChanged, SaveDisplaySetup, WritePage, EditField, ColorMethods, ColorHex, ColorPicker, ApplyValue
  , DimmingSetup, TagInfoSetup, ToggleDimming, CycleDimTimeout, CycleDimPercent, ToggleHideTag, CycleHideSeconds,
  ReconnectWifi
  , DimTimeoutPicker, DimPercentPicker, HideSecondsPicker, SelectSettingValue,
  WebSettings, Version,
  IntegrationRefreshU1, IntegrationAssignHead, IntegrationSendTag,
  IntegrationTagConfirm, IntegrationConfirmTag, IntegrationCancelTag,
  IntegrationSpoolToU1,
  U1HeadActions, U1Browse, U1LookupId, U1SpoolDetail,
  U1SelectHead, U1BrowseId, U1SubmitId, U1BrowseVendors, U1BrowseMaterials,
  U1BrowseSpools, U1PickEntry, U1BrowsePrev, U1BrowseNext, U1ConfirmSpool,
  U1CancelSelection, TagToU1, CancelU1TagScan, CancelSpoolmanLookup,
  U1StartFreshTagRead, IntegrationDiscardTag, U1TagAssign, U1SendUnlinked
  , SpoolmanDetail, SpoolmanInfo, SpoolmanDeleteTags, SpoolmanConfirmDeleteTags,
  SpoolmanAssignTag, SpoolmanCancelDetail
  , SpoolmanLinkConfirm, SpoolmanConfirmLink, SpoolmanCancelLink
};

enum class Field : uint8_t { Manufacturer, Material, Color, Variant, NozzleMin, NozzleMax, BedMin, BedMax, Alpha, Weight, Diameter, Extra1, Extra2, Extra3, Extra4 };
const char* editValue();
void showWriteSuccess();
void showWriteValidationError(const char* text);

struct PickerOption { char name[48]; uint16_t id; uint32_t rgb; };

struct View {
  bool nfcReady;
  bool wifiConnected;
  bool autoReadEnabled;
  TagFormat format;
  OpenSpoolTier tier;
  uint8_t materialIndex;
  uint8_t colorIndex;
  uint8_t page;
  uint8_t variantIndex;
  const TagRecord* draft;
  const TagRecord* readRecord;
  const char* readUid;
  const char* rawJson;
  const char* wifiSsid;
  const char* wifiIp;
  int wifiRssi;
  bool detailEnabled;
  bool rawEnabled;
  uint8_t detailsPage;
  uint8_t brightness;
  uint8_t contrast;
  bool dimEnabled;
  uint8_t dimTimeoutChoice;
  uint8_t dimPercent;
  uint8_t tagHideSeconds;
  bool tagHideEnabled;
  bool hotspotActive, canStartHotspot;
  uint8_t manufacturerIndex;
  const PickerOption* manufacturers;
  uint8_t manufacturerCount;
  const PickerOption* openMaterials;
  uint8_t openMaterialCount;
  const PickerOption* openVariants;
  uint8_t openVariantCount;
  const PickerOption* openColors;
  uint8_t openColorCount;
  uint8_t fieldMask;
  const char* colorCaption;
  Field editField;
  const char* integrationStatus;
  bool integrationBusy;
  int selectedSpoolId;
  uint8_t integrationTargetHead;
  const char* integrationTagColor;
  uint8_t u1Head;
  const char* u1HeadVendor[4];
  const char* u1HeadMaterial[4];
  uint32_t u1HeadColor[4];
  bool u1HeadColorValid[4];
  const char* u1HeadColorName[4];
  uint8_t u1BrowseKind, u1BrowseCount;
  uint16_t u1BrowsePage;
  bool u1BrowseHasNext;
  const char* u1BrowseLabels[6];
  uint32_t u1BrowseColors[6];
  const char* u1SelectedLabel;
  const char* u1SelectedWeight;
  Screen u1SpoolDetailBack;
  uint32_t u1SelectedColor;
  bool u1SelectedColorValid;
  bool u1AssigningTag;
  bool spoolmanBrowseFlow;
  bool spoolmanIdLookupFlow;
  bool spoolmanHasTags;
  const char* spoolmanTagUids;
  bool spoolmanUidOwnerFound;
  bool spoolmanUidOwnerIsTarget;
  const char* spoolmanOwnerLabel;
  const TagRecord* displayRecord;
  float remainingWeight;
  int displaySpoolId;
  bool u1SupportEnabled;
  bool spoolmanSupportEnabled;
};

constexpr uint8_t kItemsPerPage = 6;
using Action = void (*)(Screen target, uint8_t index);

// Called only by the LVGL thread. Each page owns its widgets until the next show().
void show(Screen page, const View& view, Action action);
void setWifi(bool connected);
void status(const char* message, bool error = false);
void result(const TagRecord& record, const char* uid, const char* colorName,
            uint32_t color, bool detailsEnabled, const TagRecord* displayRecord = nullptr,
            float remainingWeight = -1, bool u1SupportEnabled = true);
void closeResult();
void showSpoolmanSearching();
void closeSpoolmanSearching();
void showSpoolmanNotFound();
void showSpoolmanUidAlreadyAssigned();
void showSpoolmanLookupError(bool ambiguous = false);
void showSpoolIdNotFound();
void showU1TagWait(bool nfcReady);
void closeU1TagWait();
void otaStart();
void otaSetProgress(uint8_t percent);
void otaClose();
void showHotspot(const char* ssid, const char* password, const char* url);
void closeHotspot();

} // namespace ui
} // namespace boxrfid
