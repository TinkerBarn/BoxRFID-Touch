#include <Arduino.h>
#include <WiFi.h>
#include <atomic>
#include <memory>
#include <esp_system.h>
#include <driver/uart.h>
#include <esp32/rom/ets_sys.h>
#include "services/sd_card.h"
#include <WebServer.h>
#include <HTTPClient.h>
#include <WiFiClient.h>
#include <DNSServer.h>
#include <Update.h>
#include <ESPmDNS.h>
#include <Wire.h>
#include <Adafruit_PN532.h>
#include <ArduinoJson.h>
#include <Preferences.h>
#include <SPIFFS.h>
#include <stdlib.h>
#include <errno.h>
#include "BoxRfidWebDashboardGzip.h"
#include "model/tag_record.h"
#include "i18n/i18n.h"
#include "services/tag_writer.h"
#include "services/screen_capture.h"
#include "services/qidi_cfg.h"
#include "services/integration.h"
#include <TFT_eSPI.h>
#include <XPT2046_Touchscreen.h>
#ifndef BOXRFID_VERSION
#define BOXRFID_VERSION "dev"
#endif
#ifndef BOXRFID_BUILD_NUMBER
#define BOXRFID_BUILD_NUMBER "dev"
#endif
#include <lvgl.h>
#include "ui/touch_ui.h"
#include "ui/palette.h"

using boxrfid::ui::Screen;
using boxrfid::i18n::tr;
using boxrfid::i18n::Key;
using boxrfid::i18n::Language;
namespace ui = boxrfid::ui;

static constexpr int TOUCH_IRQ = 36;
static constexpr int PN532_SDA = 27;
static constexpr int PN532_SCL = 22;
// Existing BoxRFID CYD wiring uses a separate VSPI bus for touch.
static constexpr int TOUCH_SCLK = 25;
static constexpr int TOUCH_MISO = 39;
static constexpr int TOUCH_MOSI = 32;
static TFT_eSPI tft;
static SPIClass touchscreenSPI(VSPI);
static XPT2046_Touchscreen touch(TOUCH_CS, TOUCH_IRQ);
// The UART and ROM log callbacks can run on either core. They only copy bytes
// into the ring. HTTP serialization and SD writes run outside the spinlock.
static void IRAM_ATTR captureRomChar(char c);
class WebLog {
 public:
  static constexpr size_t capacity = 3072;
  std::atomic<bool> enabled{false};

  // Reserve internal, byte-addressable RAM only on first use. ROM logging
  // can run while the flash cache is unavailable. Keep the last snapshot on stop.
  bool start() {
    if (!data_) data_ = static_cast<char*>(heap_caps_malloc(capacity, MALLOC_CAP_INTERNAL | MALLOC_CAP_8BIT));
    if (!data_) return false;
    enabled.store(true);
    ets_install_putc2(captureRomChar);
    return true;
  }

  void append(const char* bytes, size_t count);

  void clear() {
    portENTER_CRITICAL(&mux_);
    used_ = head_ = pending_ = 0;
    portEXIT_CRITICAL(&mux_);
  }

  size_t snapshot(char* output, bool drainSd = false) {
    portENTER_CRITICAL(&mux_);
    size_t count = drainSd ? pending_ : used_;
    size_t start = (head_ + capacity - count) % capacity;
    size_t first = min(count, capacity - start);
    if (count) {
      memcpy(output, data_ + start, first);
      if (first < count) memcpy(output + first, data_, count - first);
    }
    if (drainSd) pending_ = 0;
    portEXIT_CRITICAL(&mux_);
    output[count] = 0;
    return count;
  }

  bool flushDue(bool timer) {
    portENTER_CRITICAL(&mux_);
    bool due = pending_ && (timer || pending_ >= capacity / 2 || !enabled.load());
    portEXIT_CRITICAL(&mux_);
    return due;
  }

 private:
  portMUX_TYPE mux_ = portMUX_INITIALIZER_UNLOCKED;
  char* data_ = nullptr;
  size_t head_ = 0, used_ = 0, pending_ = 0;
};
void IRAM_ATTR WebLog::append(const char* bytes, size_t count) {
  if (!enabled.load(std::memory_order_acquire)) return;
  if (count > capacity) { bytes += count - capacity; count = capacity; }
  portENTER_CRITICAL_SAFE(&mux_);
  if (enabled.load(std::memory_order_relaxed)) {
    size_t first = count < capacity - head_ ? count : capacity - head_;
    memcpy(data_ + head_, bytes, first);
    if (first < count) memcpy(data_, bytes + first, count - first);
    head_ += count;
    if (head_ >= capacity) head_ -= capacity;
    used_ = used_ + count < capacity ? used_ + count : capacity;
    pending_ = pending_ + count < capacity ? pending_ + count : capacity;
  }
  portEXIT_CRITICAL_SAFE(&mux_);
}

static WebLog appLog;

// HardwareSerial and libraries use UART0, while Arduino log_printf uses the
// ROM's second output channel. Neither hook writes back into the console.
extern "C" int __real_uart_write_bytes(uart_port_t port, const void* src, size_t size);
extern "C" int __wrap_uart_write_bytes(uart_port_t port, const void* src, size_t size) {
  const int written = __real_uart_write_bytes(port, src, size);
  if (port == UART_NUM_0 && written > 0) appLog.append(static_cast<const char*>(src), written);
  return written;
}
static void IRAM_ATTR captureRomChar(char c) { appLog.append(&c, 1); }
static WebServer server(80);
static DNSServer dnsServer;
static Preferences preferences;
namespace integration = boxrfid::integration;
static integration::Config integrationConfig;
struct IntegrationJob {
  integration::Config config;
  char action[12] = {};
  char targetFormat[12] = {};
  char vendor[48] = {}, material[48] = {};
  unsigned offset = 0, count = 0;
  bool more = false;
  int spoolId = 0, code = 0;
  uint8_t head = 0, uidLen = 0, uid[10] = {};
  char uidText[32] = {};
  uint32_t confirmation = 0;
  uint32_t stackRemaining=0, freeHeap=0, maxHeapBlock=0;
  bool applied = false;
  bool displayRequest = false;
  bool unlinkedOnly = false;
  boxrfid::TagRecord tag;
  integration::Spool spools[6];
  integration::State state;
};
static IntegrationJob* integrationJob = nullptr;
static std::atomic<bool> integrationBusy{false};
static uint32_t integrationJobSequence = 0, lastTagRevision = 0;
struct IntegrationUi {
  char status[96] = {};
  int selected = 0;
  uint8_t confirmHead = 255;
  uint32_t confirmation = 0;
  uint32_t tagRevision = 0;
  uint8_t tagHead = 0;
  char confirmAction[12] = {};
  uint8_t u1Head=0, browseKind=0, browseCount=0;
  uint16_t browsePage=0;
  bool browseHasNext=false;
  char browseVendor[48]={}, browseMaterial[48]={};
  char browseLabels[6][96]={}, headVendor[4][48]={}, headMaterial[4][48]={};
  char headColorNames[4][48]={}, selectedLabel[120]={}, selectedWeight[32]={};
  uint32_t headColors[4]={}, browseColors[6]={};
  bool headColorValid[4]={}, selectedColorValid=false;
  bool u1AssigningTag=false;
  bool spoolmanBrowseFlow=false, spoolmanAssignmentFlow=false, spoolmanAssignToU1=false, spoolmanHasTags=false;
  bool spoolmanUidOwnerFound=false, spoolmanUidOwnerIsTarget=false, spoolmanUpdatedPending=false;
  bool spoolIdLookupPending=false, spoolmanIdLookupFlow=false;
  char spoolmanTagUids[160]={}, spoolmanOwnerLabel[120]={};
  Screen spoolDetailBack=Screen::U1Browse;
  uint32_t selectedColor=0;
  integration::Spool browseSpools[6];
};
static IntegrationUi* integrationUi = nullptr;

static void integrationWorker(void*) {
  IntegrationJob& j = *integrationJob;
  if (!strcmp(j.action, "health")) j.code = integration::spoolHealth(j.config);
  else if (!strcmp(j.action, "spools")) j.code = integration::spoolPage(j.config,j.offset,j.spools,6,j.count);
  else if (!strcmp(j.action,"vendors") || !strcmp(j.action,"materials") || !strcmp(j.action,"colors")) {
    std::unique_ptr<integration::BrowsePage> page(new(std::nothrow) integration::BrowsePage);
    const auto kind=!strcmp(j.action,"vendors")?integration::BrowseKind::Vendors:!strcmp(j.action,"materials")?integration::BrowseKind::Materials:integration::BrowseKind::Spools;
    if(!page) j.code=integration::Transport;
    else {j.code=integration::spoolBrowse(j.config,kind,j.vendor,j.material,j.offset/6,*page,6000,j.unlinkedOnly);
      j.count=page->count;j.more=page->hasNext;for(unsigned i=0;i<page->count;i++)j.spools[i]=page->items[i];}
  }
  else if (!strcmp(j.action,"lookup")) {j.code=integration::spoolGet(j.config,j.spoolId,j.spools[0]);j.count=j.code==integration::Ok?1:0;}
  else if (!strcmp(j.action, "useSpool")) {j.code=integration::spoolGet(j.config,j.spoolId,j.spools[0]);j.count=j.code==integration::Ok?1:0;}
  else if (!strcmp(j.action,"linkUid")) {
    j.code=integration::spoolGet(j.config,j.spoolId,j.spools[0]);
    if(j.code==integration::Ok)j.code=integration::spoolLinkUid(j.config,j.spoolId,j.uidText);
    j.count=j.code==integration::Ok?1:0;
  }
  else if (!strcmp(j.action,"clearTags")) j.code=integration::spoolClearTags(j.config,j.spoolId);
  else if (!strcmp(j.action,"moveUid")) j.code=integration::spoolMoveUid(j.config,j.spoolId,j.uidText);
  else if (!strcmp(j.action, "state")) j.code = integration::u1State(j.config,j.state);
  else if (!strcmp(j.action, "assign")) j.code = integration::assignSpool(j.config,j.spoolId,j.head,j.confirmation);
  else if (!strcmp(j.action, "sendTag")) j.code = integration::sendTag(j.config,j.tag,j.uid,j.uidLen,j.head,j.confirmation);
  else j.code = integration::Invalid;
  j.stackRemaining=uxTaskGetStackHighWaterMark(nullptr);j.freeHeap=ESP.getFreeHeap();
  j.maxHeapBlock=heap_caps_get_largest_free_block(MALLOC_CAP_8BIT);
  integrationBusy.store(false, std::memory_order_release);
  vTaskDelete(nullptr);
}
static bool webStarted=false;
static bool integrationUiRefreshPending=false;
static bool mdnsStarted=false;
static Adafruit_PN532 nfc(PN532_SDA, PN532_SCL);
static bool nfcReady = false;
static bool scanRequested = false;
static bool autoReadEnabled = true;
static bool tagDetailsEnabled = true;
static bool rawDetailsEnabled = false;
static bool dimEnabled = true;
static uint8_t dimTimeoutChoice = 2; // 30 seconds
static uint8_t dimPercent = 10;
static bool autoHideTagEnabled = true;
static uint8_t tagHideSeconds = 5;
static uint8_t displayBrightness = 100;
static uint8_t displayContrast = 50;
static uint8_t openSpoolFieldMask = 0x07; // legacy defaults: nozzle, bed, alpha
static char openSpoolDiameter[6] = "1.75";
static ui::Field writeEditField = ui::Field::Material;
static ui::PickerOption uiPickerOptions[48];
static uint8_t uiPickerCount = 0;
static char writeColorCaption[48] = {};
static bool customWriteColor = false;
static uint8_t writePageIndex = 0;
static uint32_t lastInteractionAt = 0;
static bool displayDimmed = false;
static bool hotspotActive = false, hotspotPopupShown = false, offerHotspot = false;
static bool hotspotUserRequested = false;
static uint32_t wifiAttemptAt = 0;
static String configuredSsid;
static String configuredBssid;
static uint32_t wifiNextRoamScan=0;
static bool wifiRoamScanPending=false;
static constexpr char setupSsid[]="BoxRFID-Setup";
static constexpr char setupPassword[]="boxrfid1";
static constexpr uint8_t BACKLIGHT_PIN = 21;
static constexpr uint8_t BACKLIGHT_CHANNEL = 7;
static bool tagPopupVisible = false;
static bool u1SelectingReadTag = false, u1WaitingForTag = false;
static uint32_t u1SelectionTagRevision = 0;
static bool awaitingTagRemoval = false;
static uint32_t tagPopupOpenedAt = 0;
static uint32_t tagAbsentSince = 0;
static boxrfid::TagRecord lastReadRecord;
static boxrfid::TagRecord* spoolmanDisplayRecord = nullptr;
static bool hasSpoolmanDisplay = false;
static float spoolmanRemainingWeight = -1;
static int spoolmanMatchedId = 0;
enum class TagLookupPhase : uint8_t { Idle, Queued, Running, Notice };
struct TagLookupJob {
  integration::Config config;
  char uid[32] = {};
  uint32_t revision = 0;
  int result = integration::Transport;
  integration::Spool spool;
};
static TagLookupJob* tagLookupJob = nullptr;
static std::atomic<bool> tagLookupBusy{false};
static TagLookupPhase tagLookupPhase = TagLookupPhase::Idle;
static bool tagLookupForU1 = false;
static bool tagNotFoundForU1 = false;
static uint32_t tagLookupNoticeAt = 0;
static void tagLookupWorker(void*) {
  TagLookupJob& j=*tagLookupJob;
  j.result=integration::spoolFindUid(j.config,j.uid,j.spool);
  if(j.result==integration::Ok) {
    const int sync=integration::spoolSyncUidFields(j.config,j.spool.id);
    if(sync!=integration::Ok)Serial.printf("Spoolman UID mirror incomplete: spool=%d result=%d\n",j.spool.id,sync);
  }
  tagLookupBusy.store(false,std::memory_order_release);
  vTaskDelete(nullptr);
}
static uint8_t lastQidiBlock[16] = {};
static char lastReadUid[32] = {};
static char lastRawJson[1200] = "{}";
static Screen currentScreen = Screen::Home;
static boxrfid::TagFormat writeFormat=boxrfid::TagFormat::QidiMifareClassic;
static boxrfid::OpenSpoolTier writeTier=boxrfid::OpenSpoolTier::Unknown;
// Keep separate drafts so an index can never migrate to a different catalog.
struct WriteSelection { uint8_t manufacturer = 0, material = 0, color = 0, variant = 0; };
static WriteSelection qidiSelection{}, openSelection{};
static WriteSelection& selection() {
  return writeFormat == boxrfid::TagFormat::QidiMifareClassic ? qidiSelection : openSelection;
}
static boxrfid::TagRecord writeDraft;
static size_t lastDefaultsWritten = 0, lastDefaultsExpected = 0;
static bool lastDefaultsOpened = false;
static char lastDefaultsKey[16] = {};
static boxrfid::ScreenCapture screenCapture;
static bool captureScreen = false;
static uint16_t captureNextRow = 0;
static lv_display_t* display;
static lv_indev_t* pointer;
// LVGL partial rendering needs at least about 1/10 of the screen buffer.
static uint16_t* pixels = nullptr;
static bool otaFailed = false;
static bool otaInProgress = false;
static uint8_t* qidiUploadBuffer = nullptr;
static size_t qidiUploadLength = 0;
static size_t qidiUploadCapacity=0;
static bool qidiUploadComplete=false;
static int qidiUploadError=0;
enum class Job { Idle, Running, Received, Finished };
static std::atomic<Job> qidiJobState{Job::Idle};
static uint32_t qidiJobId=0;
static int qidiJobError=0;
static uint32_t qidiJobSequence = 0;
static bool qidiJobInstall = false;
static int qidiJobHttpCode = 0;
static char qidiJobAddress[129] = {};
static char qidiJobUrl[220] = {};
static char qidiVerifiedAddress[129] = {};
static uint8_t* qidiJobBuffer = nullptr;
static size_t qidiJobLength = 0;
static size_t otaTotalBytes = 0;
static size_t otaReceivedBytes = 0;
static const char* otaFailureReason = "Unbekannter Fehler";
static uint32_t otaLastUiService = 0;
static uint32_t lvglTick() { return millis(); }
static void pauseTouchForSd() {
  pinMode(TOUCH_CS, OUTPUT);
  digitalWrite(TOUCH_CS, HIGH);
  touchscreenSPI.end();
}
static void restoreTouchAfterSd() {
  pinMode(5, OUTPUT);
  digitalWrite(5, HIGH);
  pinMode(TOUCH_CS, OUTPUT);
  digitalWrite(TOUCH_CS, HIGH);
  touchscreenSPI.begin(TOUCH_SCLK, TOUCH_MISO, TOUCH_MOSI, TOUCH_CS);
  touch.isrWake = true;
}

static bool normalizeQidiPrinterAddress(const String& input, char (&url)[220], char (&address)[129]) {
  String value=input; value.trim();
  if(!value.length() || value.length()>128)return false;
  if(value.startsWith("https://"))return false;
  if(value.startsWith("http://"))value.remove(0,7);
  const int slash=value.indexOf('/');
  String authority=slash<0?value:value.substring(0,slash);
  const String path=slash<0?"":value.substring(slash);
  if(path.length() && path!="/" && path!="/server/files/config/officiall_filas_list.cfg")return false;
  if(!authority.length() || authority.length()>128)return false;
  authority.toLowerCase();
  int colon=authority.indexOf(':');
  if (colon>=0) {
    String port=authority.substring(colon+1);
    if (!colon || !port.length() || port.length()>5 || port.toInt()<1 || port.toInt()>65535) return false;
    for (size_t i=0;i<port.length();++i) if (!isdigit(port[i])) return false;
  }
  String host=colon<0?authority:authority.substring(0,colon);
  if (host.endsWith(".") || host.indexOf("..")>=0 || host.startsWith("-") || host.endsWith("-")) return false;
  for(size_t i=0;i<authority.length();++i){const char c=authority[i];if(!((c>='a'&&c<='z')||(c>='A'&&c<='Z')||(c>='0'&&c<='9')||c=='.'||c=='-'||c==':'))return false;}
  if(authority[0]=='.' || authority[authority.length()-1]=='.')return false;
  strlcpy(address,authority.c_str(),129);
  const int n=snprintf(url,sizeof(url),"http://%s/server/files/config/officiall_filas_list.cfg",address);
  return n>0 && static_cast<size_t>(n)<sizeof(url);
}

class QidiBodySink final : public Stream {
 public:
  QidiBodySink(uint8_t* data,size_t capacity):data_(data),capacity_(capacity){}
  size_t write(uint8_t byte) override { return write(&byte,1); }
  size_t write(const uint8_t* data,size_t length) override {
    if(length>capacity_-size_){overflow_=true;return 0;}
    memcpy(data_+size_,data,length);size_+=length;return length;
  }
  int available() override{return 0;}
  int read() override{return -1;}
  int peek() override{return -1;}
  void flush() override{}
  size_t size()const{return size_;}
  bool overflow()const{return overflow_;}
 private:
  uint8_t* data_;size_t capacity_;size_t size_=0;bool overflow_=false;
};

// This core's HTTPClient may wait forever for a stalled response body.
class QidiClient final : public WiFiClient {
  const uint32_t started=millis();
 public:
  uint8_t connected() override {
    if (millis()-started>20000) { stop(); return 0; }
    return WiFiClient::connected();
  }
};

static void fetchQidiFile() {
  uint8_t* buffer=nullptr; size_t received=0; int result=-1;
  QidiClient client;HTTPClient http;http.setTimeout(7500);http.setConnectTimeout(5000);http.setReuse(false);
  if(http.begin(client,qidiJobUrl)){
    result=http.GET();
    if(result==HTTP_CODE_OK){
      const int expected=http.getSize();
      if(expected>static_cast<int>(boxrfid::kQidiCfgMaxBytes))result=413;
      else{
        const size_t capacity=expected>0?size_t(expected):boxrfid::kQidiCfgMaxBytes;
        buffer=static_cast<uint8_t*>(malloc(capacity));
        if(!buffer)result=503;
        else{
          QidiBodySink sink(buffer,capacity);
          const int copied=http.writeToStream(&sink);
          received=sink.size();
          result=(copied>=0 && received && !sink.overflow() && (expected<0 || received==static_cast<size_t>(expected)))?HTTP_CODE_OK:-1;
          if(sink.overflow())result=413;
        }
      }
    }
    http.end();
  }
  if(result!=HTTP_CODE_OK){free(buffer);buffer=nullptr;received=0;}
  qidiJobBuffer=buffer; qidiJobLength=received; qidiJobHttpCode=result;
}

static void qidiPrinterJobTask(void*) {
  fetchQidiFile(); // destroy the HTTP client before deleting the FreeRTOS task
  qidiJobState=Job::Received;
  vTaskDelete(nullptr);
}

static bool qidiBusy() {
  const Job state=qidiJobState.load();
  return state==Job::Running || state==Job::Received;
}

static bool startQidiPrinterJob(const char* address, bool install) {
  if(qidiBusy())return false;
  if(qidiJobBuffer){free(qidiJobBuffer);qidiJobBuffer=nullptr;}
  char url[220],normalized[129];
  if(!normalizeQidiPrinterAddress(String(address),url,normalized) || WiFi.status()!=WL_CONNECTED)return false;
  strlcpy(qidiJobUrl,url,sizeof(qidiJobUrl)); strlcpy(qidiJobAddress,normalized,sizeof(qidiJobAddress));
  qidiJobInstall=install; qidiJobLength=0; qidiJobHttpCode=0;
  if(!++qidiJobSequence)++qidiJobSequence;
  qidiJobId=qidiJobSequence; qidiJobState=Job::Running;
  if(xTaskCreatePinnedToCore(qidiPrinterJobTask,"qidi-cfg",8192,nullptr,1,nullptr,0)!=pdPASS){qidiJobState=Job::Idle;return false;}
  return true;
}

static void sendQidiCatalogSummary(int status=200) {
  JsonDocument result;
  result["ok"]=true; result["factory"]=!boxrfid::qidiCfgUsingCustom();
  result["materials"]=boxrfid::materialCatalog(boxrfid::TagFormat::QidiMifareClassic).count;
  result["colors"]=ui::colorCount(boxrfid::TagFormat::QidiMifareClassic);
  result["vendors"]=boxrfid::qidiCfgVendorCount();
  result["storage"]=boxrfid::qidiCfgStorageName();
  preferences.begin("boxrfid",true); result["printerHost"]=preferences.getString("qidiHost",""); preferences.end();
  String body; serializeJson(result,body); server.send(status,"application/json",body);
}






static void drawBuffer(lv_display_t*, const lv_area_t* area, uint8_t* data) {
  uint32_t w = area->x2 - area->x1 + 1, h = area->y2 - area->y1 + 1;
  if (captureScreen) {
    if (area->x1 != 0 || w != boxrfid::ScreenCapture::kWidth || area->y1 != captureNextRow) {
      captureScreen = false;
    } else {
      const uint16_t* source = reinterpret_cast<const uint16_t*>(data);
      for (uint32_t row = 0; row < h; ++row) {
        if (!screenCapture.appendRow(source + row * w, static_cast<uint16_t>(area->y1 + row))) {
          captureScreen = false;
          break;
        }
        ++captureNextRow;
      }
    }
  }
  uint16_t* source = reinterpret_cast<uint16_t*>(data);
  const float contrast = displayContrast / 50.0f;
  if (displayContrast != 50) {
    for (uint32_t i = 0; i < w * h; ++i) {
      const uint16_t px = source[i];
      uint8_t r = (px >> 11) & 31, g = (px >> 5) & 63, b = px & 31;
      int rr = constrain((int)((r * 255.0f / 31.0f - 128.0f) * contrast + 128.0f), 0, 255);
      int gg = constrain((int)((g * 255.0f / 63.0f - 128.0f) * contrast + 128.0f), 0, 255);
      int bb = constrain((int)((b * 255.0f / 31.0f - 128.0f) * contrast + 128.0f), 0, 255);
      source[i] = ((rr * 31 / 255) << 11) | ((gg * 63 / 255) << 5) | (bb * 31 / 255);
    }
  }
  tft.startWrite(); tft.setAddrWindow(area->x1, area->y1, w, h);
  // LVGL stores RGB565 pixels in little-endian memory; TFT_eSPI expects
  // swapped bytes when pushing a raw LVGL draw buffer to the ILI9341.
  tft.setSwapBytes(true);
  tft.pushPixels(source, w * h); tft.endWrite();
  lv_display_flush_ready(display);
}
static void serviceOtaUpload() {
  const uint32_t now = millis();
  // Throttle display updates without delaying flash writes.
  // Calling the full LVGL timer and yielding on every TCP chunk throttles the
  // receive loop without making the bar visibly smoother.
  if (now - otaLastUiService >= 750) {
    uint8_t percent = 0;
    if (otaTotalBytes) {
      const size_t calculated = (otaReceivedBytes * 100) / otaTotalBytes;
      percent = static_cast<uint8_t>(calculated > 99 ? 99 : calculated);
    }
    ui::otaSetProgress(percent);
    lv_refr_now(display);
    otaLastUiService = now;
  }
}
static void touchRead(lv_indev_t*, lv_indev_data_t* data) {
  if (!touch.touched()) { data->state = LV_INDEV_STATE_RELEASED; return; }
  lastInteractionAt = millis();
  if (displayDimmed) { displayDimmed = false; ledcWrite(BACKLIGHT_CHANNEL, displayBrightness * 255 / 100); }
  TS_Point p = touch.getPoint();
  data->state = LV_INDEV_STATE_PRESSED;
  data->point.x = constrain(map(p.x, 200, 3900, 0, 320), 0, 319);
  data->point.y = constrain(map(p.y, 240, 3800, 0, 240), 0, 239);
}
static void runWrite();
static void prepareWriteDraft();
static void copyLastReadToWrite();
static void screenEvent(Screen target, uint8_t index);
static void populateWriteView(ui::View& view, Screen page);
static void compactAdditionalColors() {
  char compact[4][10] = {};
  uint8_t count = 0;
  for (uint8_t i=0; i<4; ++i) if (writeDraft.additionalColorHex[i][0] && count<4)
    strlcpy(compact[count++], writeDraft.additionalColorHex[i], sizeof(compact[0]));
  memcpy(writeDraft.additionalColorHex, compact, sizeof(compact));
  writeDraft.additionalColorCount = count;
}

static void writeDefaultsKey(char* key, size_t size) {
  if (writeFormat == boxrfid::TagFormat::QidiMifareClassic) strlcpy(key, "writeQidi", size);
  else snprintf(key, size, "writeOs%u", static_cast<unsigned>(writeTier));
}

static void saveWriteDefaults() {
  if (writeFormat == boxrfid::TagFormat::Unknown) return;
  JsonDocument d;
  d["manufacturerIndex"] = selection().manufacturer; d["materialIndex"] = selection().material;
  d["colorIndex"] = selection().color; d["variantIndex"] = selection().variant;
  d["qidiMaterialId"] = writeDraft.qidiMaterialId; d["qidiColorId"] = writeDraft.qidiColorId;
  d["qidiManufacturerId"] = writeDraft.qidiManufacturerId;
  d["brand"] = writeDraft.brand; d["material"] = writeDraft.material; d["subtype"] = writeDraft.subtype;
  d["colorHex"] = writeDraft.colorHex; d["alpha"] = writeDraft.alpha;
  d["minTemp"] = writeDraft.minTemp; d["maxTemp"] = writeDraft.maxTemp;
  d["bedMinTemp"] = writeDraft.bedMinTemp; d["bedMaxTemp"] = writeDraft.bedMaxTemp;
  d["weight"] = writeDraft.weight; d["diameter"] = writeDraft.diameter;
  JsonArray extra = d["additionalColors"].to<JsonArray>();
  for (uint8_t i=0;i<writeDraft.additionalColorCount&&i<4;++i) extra.add(writeDraft.additionalColorHex[i]);
  String json; serializeJson(d,json); char key[16]; writeDefaultsKey(key,sizeof(key));
  char path[32]; snprintf(path, sizeof(path), "/%s.json", key);
  File file = SPIFFS.open("/write-defaults.tmp", FILE_WRITE);
  const bool opened = bool(file);
  size_t written = opened ? file.print(json) : 0;
  if (opened) file.close();
  char backup[32]; snprintf(backup, sizeof(backup), "/%s.bak", key);
  if (!SPIFFS.exists(path) && SPIFFS.exists(backup)) SPIFFS.rename(backup, path);
  bool movedOld = false;
  if (written == json.length() && SPIFFS.exists(path)) {
    if (SPIFFS.exists(backup) && !SPIFFS.remove(backup)) written = 0;
    if (written && !(movedOld = SPIFFS.rename(path, backup))) written = 0;
  }
  if (!written || written != json.length() || !SPIFFS.rename("/write-defaults.tmp", path)) {
    SPIFFS.remove("/write-defaults.tmp");
    if (movedOld) SPIFFS.rename(backup, path);
    written = 0;
  } else if (movedOld) SPIFFS.remove(backup);
  lastDefaultsOpened = opened;
  lastDefaultsWritten = written;
  lastDefaultsExpected = json.length();
  strlcpy(lastDefaultsKey, key, sizeof(lastDefaultsKey));
  Serial.printf("Write defaults saved: key=%s bytes=%u/%u brand='%s' material='%s' color='%s'\n",
                key, unsigned(written), unsigned(json.length()), writeDraft.brand,
                writeDraft.material, writeDraft.colorHex);
}

static bool loadWriteDefaults() {
  char key[16]; writeDefaultsKey(key,sizeof(key));
  char path[32]; snprintf(path, sizeof(path), "/%s.json", key);
  char backup[32]; snprintf(backup, sizeof(backup), "/%s.bak", key);
  if (!SPIFFS.exists(path) && SPIFFS.exists(backup)) SPIFFS.rename(backup, path);
  File file = SPIFFS.open(path, FILE_READ);
  bool opened = bool(file);
  String json = opened ? file.readString() : String();
  if (opened) file.close();
  // Read defaults from older firmware when no flash file exists yet.
  if (!opened && preferences.begin("boxrfid",true)) {
    json = preferences.getString(key, "");
    preferences.end();
  }
  if (json.isEmpty()) {
    Serial.printf("Write defaults missing: key=%s opened=%u\n", key, opened);
    return false;
  }
  JsonDocument d;
  const DeserializationError error = deserializeJson(d,json);
  if (error) {
    Serial.printf("Write defaults invalid: key=%s error=%s bytes=%u\n",
                  key, error.c_str(), unsigned(json.length()));
    return false;
  }
  writeDraft = boxrfid::TagRecord{};
  selection().manufacturer = d["manufacturerIndex"] | 0;
  selection().material = d["materialIndex"] | 0;
  selection().color = d["colorIndex"] | 0;
  selection().variant = d["variantIndex"] | 0;
  writeDraft.qidiMaterialId=d["qidiMaterialId"]|0; writeDraft.qidiColorId=d["qidiColorId"]|0;
  writeDraft.qidiManufacturerId=d["qidiManufacturerId"]|0;
  auto copy=[&](const char* field,char* dest,size_t size){strlcpy(dest,d[field]|"",size);};
  copy("brand",writeDraft.brand,sizeof(writeDraft.brand)); copy("material",writeDraft.material,sizeof(writeDraft.material));
  copy("subtype",writeDraft.subtype,sizeof(writeDraft.subtype)); copy("colorHex",writeDraft.colorHex,sizeof(writeDraft.colorHex));
  copy("alpha",writeDraft.alpha,sizeof(writeDraft.alpha)); copy("minTemp",writeDraft.minTemp,sizeof(writeDraft.minTemp));
  copy("maxTemp",writeDraft.maxTemp,sizeof(writeDraft.maxTemp)); copy("bedMinTemp",writeDraft.bedMinTemp,sizeof(writeDraft.bedMinTemp));
  copy("bedMaxTemp",writeDraft.bedMaxTemp,sizeof(writeDraft.bedMaxTemp)); copy("weight",writeDraft.weight,sizeof(writeDraft.weight));
  copy("diameter",writeDraft.diameter,sizeof(writeDraft.diameter));
  JsonArrayConst extra=d["additionalColors"].as<JsonArrayConst>();
  for (JsonVariantConst v:extra) if (writeDraft.additionalColorCount<4) {
    strlcpy(writeDraft.additionalColorHex[writeDraft.additionalColorCount++],v.as<const char*>(),sizeof(writeDraft.additionalColorHex[0]));
  }
  writeDraft.format=writeFormat; writeDraft.openSpoolTier=writeTier;
  writeDraft.qidiModel=boxrfid::QidiModel::Plus4; writeDraft.hasQidiIds=writeFormat==boxrfid::TagFormat::QidiMifareClassic;
  Serial.printf("Write defaults loaded: key=%s brand='%s' material='%s' color='%s'\n",
                key, writeDraft.brand, writeDraft.material, writeDraft.colorHex);
  return true;
}

static void integrationCaptureTag(IntegrationJob& j) {
  j.tag=hasSpoolmanDisplay?*spoolmanDisplayRecord:lastReadRecord;
  if(j.tag.format==boxrfid::TagFormat::QidiMifareClassic && !j.tag.colorHex[0])
    snprintf(j.tag.colorHex,sizeof(j.tag.colorHex),"#%06lX",static_cast<unsigned long>(ui::qidiColorById(j.tag.qidiColorId).rgb));
  const char* p=lastReadUid;
  while(*p && j.uidLen<sizeof(j.uid)){while(*p==' ')++p;if(!*p)break;char* end=nullptr;unsigned long b=strtoul(p,&end,16);if(end==p||b>255){j.uidLen=0;break;}j.uid[j.uidLen++]=b;p=end;}
}
static bool integrationRgb(const char* hex,uint32_t& rgb) {
  if(!hex)return false; if(*hex=='#')++hex;
  size_t n=strlen(hex);if(n!=6 && n!=8)return false;
  for(size_t i=0;i<n;++i)if(!isxdigit(static_cast<unsigned char>(hex[i])))return false;
  rgb=strtoul(hex,nullptr,16);if(n==8)rgb>>=8;return true;
}
static bool loadCatalog(const char* kind, JsonDocument& doc);
static const char* integrationColorName(uint32_t rgb) {
  static char customName[48];
  JsonDocument doc;
  if(loadCatalog("colors",doc))for(JsonObjectConst item:doc["items"].as<JsonArrayConst>()) {
    uint32_t value=0;const char* hex=item["hex"]|"";
    if(integrationRgb(hex,value) && value==rgb){strlcpy(customName,item["name"]|"",sizeof(customName));if(customName[0])return customName;}
  }
  for(auto fmt:{boxrfid::TagFormat::OpenSpoolNtag,boxrfid::TagFormat::QidiMifareClassic})
    for(unsigned i=0;i<ui::colorCount(fmt);++i){auto c=ui::colorChoice(fmt,i);if(c.rgb==rgb && c.name)return c.name;}
  return "";
}
static bool startIntegrationDisplay(const char* action, uint8_t head=0) {
  if (integrationBusy.load(std::memory_order_acquire) || tagLookupBusy.load(std::memory_order_acquire) || tagLookupPhase!=TagLookupPhase::Idle || !integrationUi ||
      (integrationJob && integrationJob->displayRequest && !integrationJob->applied)) return false;
  delete integrationJob; integrationJob=new(std::nothrow) IntegrationJob;
  if(!integrationJob)return false;
  auto& j=*integrationJob; j.config=integrationConfig;j.displayRequest=true;
  strlcpy(j.action,action,sizeof(j.action));j.head=head;j.spoolId=integrationUi->selected;
  j.offset=unsigned((!strcmp(action,"vendors")||!strcmp(action,"materials")||!strcmp(action,"colors"))?integrationUi->browsePage:0)*6;
  strlcpy(j.vendor,integrationUi->browseVendor,sizeof(j.vendor));
  strlcpy(j.material,integrationUi->browseMaterial,sizeof(j.material));
  j.unlinkedOnly=integrationUi->u1AssigningTag;
  if(!strcmp(action,"linkUid")||!strcmp(action,"moveUid"))strlcpy(j.uidText,lastReadUid,sizeof(j.uidText));
  if(integrationUi->confirmHead==head && !strcmp(integrationUi->confirmAction,action)) j.confirmation=integrationUi->confirmation;
  if(!strcmp(action,"sendTag")) integrationCaptureTag(j);
  if (++integrationJobSequence == 0) ++integrationJobSequence;
  integrationBusy.store(true,std::memory_order_release);
  if(xTaskCreatePinnedToCore(integrationWorker,"integration",8192,nullptr,1,nullptr,0)!=pdPASS){integrationBusy.store(false);delete integrationJob;integrationJob=nullptr;return false;}
  return true;
}

static void showScreen(Screen page, uint8_t pickerPage = 0) {
  hotspotPopupShown = false;
  currentScreen = page;
  static char ssid[40], ip[24];
  String ssidValue = WiFi.status() == WL_CONNECTED ? WiFi.SSID() : hotspotActive ? String(setupSsid) : configuredSsid;
  String ipValue = WiFi.status() == WL_CONNECTED ? WiFi.localIP().toString() : hotspotActive ? WiFi.softAPIP().toString() : String();
  strlcpy(ssid, ssidValue.c_str(), sizeof(ssid)); strlcpy(ip, ipValue.c_str(), sizeof(ip));
  ui::View view{nfcReady, WiFi.status() == WL_CONNECTED, autoReadEnabled,
                      writeFormat, writeTier, selection().material, selection().color,
                      pickerPage, selection().variant, &writeDraft, &lastReadRecord,
                      lastReadUid, lastRawJson, ssid, ip,
                      WiFi.status() == WL_CONNECTED ? WiFi.RSSI() : 0,
                      tagDetailsEnabled, rawDetailsEnabled, pickerPage, displayBrightness, displayContrast};
  view.u1SupportEnabled=integrationConfig.u1Enabled;
  view.spoolmanSupportEnabled=integrationConfig.spoolmanEnabled;
  view.hotspotActive=hotspotActive;view.canStartHotspot=offerHotspot;
  view.manufacturerIndex = selection().manufacturer;
  view.dimEnabled = dimEnabled;
  view.dimTimeoutChoice = dimTimeoutChoice;
  view.dimPercent = dimPercent;
  view.tagHideEnabled = autoHideTagEnabled;
  view.tagHideSeconds = tagHideSeconds;
  view.fieldMask = openSpoolFieldMask;
  view.displayRecord=hasSpoolmanDisplay?spoolmanDisplayRecord:nullptr;
  view.remainingWeight=hasSpoolmanDisplay?spoolmanRemainingWeight:-1;
  view.displaySpoolId=hasSpoolmanDisplay?spoolmanMatchedId:0;
  if(integrationUi){view.integrationStatus=integrationUi->status;view.integrationBusy=integrationBusy.load();
    view.selectedSpoolId=integrationUi->selected;
    view.integrationTargetHead=integrationUi->tagHead;
    if(lastReadRecord.format==boxrfid::TagFormat::QidiMifareClassic){static char color[8];snprintf(color,sizeof(color),"#%06lX",static_cast<unsigned long>(ui::qidiColorById(lastReadRecord.qidiColorId).rgb));view.integrationTagColor=color;}
    view.u1Head=integrationUi->u1Head;view.u1BrowseKind=integrationUi->browseKind;view.u1BrowseCount=integrationUi->browseCount;view.u1BrowsePage=integrationUi->browsePage;view.u1BrowseHasNext=integrationUi->browseHasNext;
    view.u1SelectedLabel=integrationUi->selectedLabel;view.u1SelectedWeight=integrationUi->selectedWeight;view.u1SelectedColor=integrationUi->selectedColor;view.u1SelectedColorValid=integrationUi->selectedColorValid;
    view.u1SpoolDetailBack=integrationUi->spoolDetailBack;
    view.u1AssigningTag=integrationUi->u1AssigningTag;
    view.spoolmanBrowseFlow=integrationUi->spoolmanBrowseFlow;view.spoolmanIdLookupFlow=integrationUi->spoolmanIdLookupFlow;view.spoolmanHasTags=integrationUi->spoolmanHasTags;view.spoolmanTagUids=integrationUi->spoolmanTagUids;
    view.spoolmanUidOwnerFound=integrationUi->spoolmanUidOwnerFound;view.spoolmanUidOwnerIsTarget=integrationUi->spoolmanUidOwnerIsTarget;view.spoolmanOwnerLabel=integrationUi->spoolmanOwnerLabel;
    for(unsigned i=0;i<4;i++){view.u1HeadVendor[i]=integrationUi->headVendor[i];view.u1HeadMaterial[i]=integrationUi->headMaterial[i];view.u1HeadColor[i]=integrationUi->headColors[i];view.u1HeadColorValid[i]=integrationUi->headColorValid[i];view.u1HeadColorName[i]=integrationUi->headColorNames[i];}
    for(unsigned i=0;i<6;i++){view.u1BrowseLabels[i]=integrationUi->browseLabels[i];view.u1BrowseColors[i]=integrationUi->browseColors[i];}}
  populateWriteView(view, page);
  ui::show(page, view, screenEvent);
  if(u1WaitingForTag)ui::showU1TagWait(nfcReady);
  else if(tagLookupPhase==TagLookupPhase::Queued || tagLookupPhase==TagLookupPhase::Running)ui::showSpoolmanSearching();
}

static void presentTagInformation();

static void startHotspot() {
  if (!hotspotActive) {
    WiFi.mode(configuredSsid.isEmpty() ? WIFI_AP : WIFI_AP_STA);
    if (!WiFi.softAP(setupSsid,setupPassword)) {
      Serial.println("Setup AP failed");
      ui::showHotspot(nullptr,nullptr,nullptr);
      hotspotPopupShown=true;
      return;
    }
    hotspotActive=true;
    dnsServer.start(53,"*",WiFi.softAPIP());
  }
  String url="http://"+WiFi.softAPIP().toString()+"/wifi";
  ui::showHotspot(setupSsid,setupPassword,url.c_str());
  hotspotPopupShown=true;
  displayDimmed=false;
  lastInteractionAt=millis();
  ledcWrite(BACKLIGHT_CHANNEL,displayBrightness*255/100);
}

static void serviceWifi() {
  static bool wasConnected=false;
  bool connected=WiFi.status()==WL_CONNECTED;
  bool refresh=wasConnected!=connected;
  if (wasConnected && !connected) {
    wifiAttemptAt=millis();
    if (mdnsStarted) { MDNS.end(); mdnsStarted=false; }
  }
  wasConnected=connected;
  if (connected && hotspotActive && !hotspotUserRequested) {
    dnsServer.stop();
    WiFi.softAPdisconnect(true);
    hotspotActive=false;
    ui::closeHotspot();
    hotspotPopupShown=false;
  }
  bool ready=!connected && !hotspotActive && (configuredSsid.isEmpty() || millis()-wifiAttemptAt>=30000);
  if (ready!=offerHotspot) { offerHotspot=ready; refresh=true; }
  if (refresh) {
    ui::setWifi(connected);
    if (currentScreen==Screen::WifiDetails && !hotspotPopupShown) showScreen(currentScreen);
  }
  if(!connected && !configuredSsid.isEmpty() && !configuredBssid.isEmpty() && millis()-wifiAttemptAt>=30000){String pw;preferences.begin("boxrfid",true);pw=preferences.getString("password","");preferences.end();WiFi.begin(configuredSsid.c_str(),pw.c_str());wifiAttemptAt=millis();}
  if (connected && !mdnsStarted) mdnsStarted=MDNS.begin("boxrfid");
  if(connected && !otaInProgress) {
    if(wifiRoamScanPending) {
      int n=WiFi.scanComplete();
      if(n>=0) {
        int best=-1, preferred=-1;
        for(int i=0;i<n;i++)if(WiFi.SSID(i)==configuredSsid){if(best<0||WiFi.RSSI(i)>WiFi.RSSI(best))best=i;if(!configuredBssid.isEmpty()&&WiFi.BSSIDstr(i).equalsIgnoreCase(configuredBssid))preferred=i;}
        int target=preferred>=0?preferred:best;
        if(target>=0 && WiFi.BSSIDstr(target)!=WiFi.BSSIDstr()) {
          uint8_t* b=WiFi.BSSID(target);String pw;preferences.begin("boxrfid",true);pw=preferences.getString("password","");preferences.end();
          if(b){WiFi.disconnect(false,false);WiFi.begin(configuredSsid.c_str(),pw.c_str(),WiFi.channel(target),b);wifiAttemptAt=millis();}
        }
        WiFi.scanDelete();wifiRoamScanPending=false;wifiNextRoamScan=millis()+90000;
      } else if(n==WIFI_SCAN_FAILED){wifiRoamScanPending=false;wifiNextRoamScan=millis()+90000;}
    } else if(!wifiNextRoamScan || int32_t(millis()-wifiNextRoamScan)>=0) {
      if(WiFi.scanNetworks(true,true)==WIFI_SCAN_RUNNING)wifiRoamScanPending=true;
      else wifiNextRoamScan=millis()+90000;
    }
  }
  if (hotspotActive) dnsServer.processNextRequest();
}

static void screenEvent(Screen target, uint8_t index) {
  static bool writing = false;
  if (writing) return;
  scanRequested = false;
  switch (target) {
    case Screen::CancelSpoolmanLookup:
      if(tagLookupPhase==TagLookupPhase::Queued || tagLookupPhase==TagLookupPhase::Running){
        tagLookupPhase=TagLookupPhase::Idle;ui::closeSpoolmanSearching();
        if(integrationUi && integrationUi->spoolmanAssignmentFlow){
          lastTagRevision=0;lastReadUid[0]=0;lastRawJson[0]=0;lastReadRecord=boxrfid::TagRecord{};
          tagLookupForU1=false;tagNotFoundForU1=false;integrationUi->spoolmanAssignmentFlow=false;
          integrationUi->u1AssigningTag=false;integrationUi->status[0]=0;
          showScreen(Screen::SpoolmanDetail);
        } else presentTagInformation();
      }
      return;
    case Screen::U1:
      if(!integrationConfig.u1Enabled)return;
      [[fallthrough]];
    case Screen::Spoolman:
      if(target==Screen::Spoolman && !integrationConfig.spoolmanEnabled)return;
      if(!integrationUi) integrationUi=new(std::nothrow) IntegrationUi;
      if(target==Screen::U1 && integrationUi){integrationUi->spoolIdLookupPending=false;integrationUi->spoolmanIdLookupFlow=false;integrationUi->spoolmanBrowseFlow=false;integrationUi->spoolmanAssignmentFlow=false;integrationUi->spoolmanAssignToU1=false;integrationUi->u1AssigningTag=false;if(!integrationBusy.load())startIntegrationDisplay("state");}
      if(target==Screen::Spoolman && integrationUi){integrationUi->spoolIdLookupPending=false;integrationUi->spoolmanIdLookupFlow=false;integrationUi->spoolmanBrowseFlow=true;integrationUi->spoolmanAssignmentFlow=false;integrationUi->spoolmanAssignToU1=false;integrationUi->u1AssigningTag=false;integrationUi->browseKind=0;integrationUi->browsePage=0;integrationUi->browseCount=0;integrationUi->browseHasNext=false;integrationUi->browseVendor[0]=integrationUi->browseMaterial[0]=0;integrationUi->selected=0;strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));if(!integrationBusy.load())startIntegrationDisplay("vendors");}
      showScreen(target);
      return;
    case Screen::U1CancelSelection:
      u1SelectingReadTag=false;u1WaitingForTag=false;ui::closeU1TagWait();
      if(integrationUi)integrationUi->spoolIdLookupPending=false;
      if(integrationUi && integrationUi->spoolmanAssignmentFlow){integrationUi->spoolmanAssignmentFlow=false;integrationUi->u1AssigningTag=false;integrationUi->status[0]=0;showScreen(Screen::SpoolmanDetail);return;}
      if(integrationUi)integrationUi->spoolmanIdLookupFlow=false;
      if(integrationUi && integrationUi->u1AssigningTag) {
        lastTagRevision=0;lastReadUid[0]=0;lastRawJson[0]=0;lastReadRecord=boxrfid::TagRecord{};
        delete spoolmanDisplayRecord;spoolmanDisplayRecord=nullptr;hasSpoolmanDisplay=false;
        spoolmanRemainingWeight=-1;spoolmanMatchedId=0;tagPopupVisible=false;
      }
      if(integrationUi){integrationUi->confirmation=0;integrationUi->selected=0;integrationUi->u1AssigningTag=false;integrationUi->tagRevision=0;}
      if(integrationUi && !integrationBusy.load())startIntegrationDisplay("state");showScreen(Screen::U1);return;
    case Screen::U1SelectHead:
      if(integrationUi && index<4){integrationUi->u1Head=index;integrationUi->confirmation=0;integrationUi->status[0]=0;
        if(u1SelectingReadTag && u1SelectionTagRevision==lastTagRevision){u1SelectingReadTag=false;screenEvent(Screen::IntegrationSendTag,index);}
        else if(integrationUi->spoolmanAssignToU1){integrationUi->tagHead=index;integrationUi->spoolmanAssignToU1=false;integrationUi->spoolDetailBack=Screen::U1;integrationUi->status[0]=0;showScreen(Screen::U1SpoolDetail);}
        else {u1SelectingReadTag=false;integrationUi->u1AssigningTag=false;showScreen(Screen::U1HeadActions);}}
      return;
    case Screen::TagToU1:
      if(!integrationConfig.u1Enabled)return;
      if(tagPopupVisible && lastTagRevision){tagPopupVisible=false;ui::closeResult();
        if(!integrationUi)integrationUi=new(std::nothrow) IntegrationUi;
        if(integrationUi){u1SelectingReadTag=true;u1SelectionTagRevision=lastTagRevision;if(!integrationBusy.load())startIntegrationDisplay("state");showScreen(Screen::U1);}}
      return;
    case Screen::CancelU1TagScan:
      u1WaitingForTag=false;ui::closeU1TagWait();
      if(integrationUi && integrationUi->spoolmanAssignmentFlow){integrationUi->spoolmanAssignmentFlow=false;integrationUi->u1AssigningTag=false;integrationUi->status[0]=0;showScreen(Screen::SpoolmanDetail);return;}
      showScreen(Screen::U1HeadActions);return;
    case Screen::U1BrowseId:
      if(!integrationConfig.u1Enabled && currentScreen!=Screen::U1TagAssign && currentScreen!=Screen::Spoolman)return;
      if(integrationUi){integrationUi->u1AssigningTag=currentScreen==Screen::U1TagAssign;integrationUi->spoolmanIdLookupFlow=currentScreen==Screen::Spoolman;integrationUi->spoolmanBrowseFlow=integrationUi->spoolmanIdLookupFlow;integrationUi->spoolIdLookupPending=false;}
      showScreen(Screen::U1LookupId);return;
    case Screen::U1SubmitId: {
      if(!integrationConfig.u1Enabled && (!integrationUi || !integrationUi->spoolmanIdLookupFlow))return;
      const char* text=ui::editValue();char* end=nullptr;errno=0;long id=strtol(text?text:"",&end,10);
      if(!integrationUi || !text || !*text || !end || *end || errno==ERANGE || id<=0 || id>INT32_MAX){if(integrationUi)strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));return;}
      integrationUi->spoolDetailBack=Screen::U1LookupId;
      integrationUi->selected=id;integrationUi->selectedLabel[0]=integrationUi->selectedWeight[0]=0;strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));
      integrationUi->spoolIdLookupPending=true;
      if(!startIntegrationDisplay("lookup")){integrationUi->spoolIdLookupPending=false;strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));}
      return;
    }
    case Screen::U1BrowseVendors: case Screen::U1BrowseMaterials: case Screen::U1BrowseSpools: {
      if(!integrationUi)return;
      // U1 and Spoolman share the browse screens. The active screen is the
      // reliable source for the flow: U1 must never inherit Spoolman's detail UI.
      if(currentScreen!=Screen::Spoolman){integrationUi->spoolmanIdLookupFlow=false;integrationUi->spoolmanBrowseFlow=false;}
      if(target==Screen::U1BrowseVendors && !integrationUi->spoolmanBrowseFlow) {
        if(currentScreen==Screen::U1TagAssign)integrationUi->u1AssigningTag=true;
        else if(currentScreen==Screen::U1HeadActions)integrationUi->u1AssigningTag=false;
      }
      integrationUi->browseKind=target==Screen::U1BrowseVendors?0:target==Screen::U1BrowseMaterials?1:2;
      integrationUi->browsePage=0;integrationUi->browseCount=0;integrationUi->browseHasNext=false;
      strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));
      const char* action=integrationUi->browseKind==0?"vendors":integrationUi->browseKind==1?"materials":"colors";
      if(!startIntegrationDisplay(action))strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));
      showScreen(integrationUi->spoolmanBrowseFlow?Screen::Spoolman:Screen::U1Browse);return;
    }
    case Screen::U1BrowsePrev: case Screen::U1BrowseNext:
      if(!integrationUi)return;
      if(target==Screen::U1BrowsePrev && integrationUi->browsePage) --integrationUi->browsePage;
      if(target==Screen::U1BrowseNext && integrationUi->browseHasNext) {if(integrationUi->browsePage==UINT16_MAX){strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));showScreen(integrationUi->spoolmanBrowseFlow?Screen::Spoolman:Screen::U1Browse);return;}++integrationUi->browsePage;}
      integrationUi->browseCount=0;integrationUi->browseHasNext=false;
      strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));
      if(!startIntegrationDisplay(integrationUi->browseKind==0?"vendors":integrationUi->browseKind==1?"materials":"colors"))strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));
      showScreen(integrationUi->spoolmanBrowseFlow?Screen::Spoolman:Screen::U1Browse);return;
    case Screen::U1PickEntry:
      if(!integrationUi || index>=integrationUi->browseCount)return;
      if(integrationUi->browseKind==0){strlcpy(integrationUi->browseVendor,integrationUi->browseSpools[index].vendor,sizeof(integrationUi->browseVendor));screenEvent(Screen::U1BrowseMaterials,0);}
      else if(integrationUi->browseKind==1){strlcpy(integrationUi->browseMaterial,integrationUi->browseSpools[index].material,sizeof(integrationUi->browseMaterial));screenEvent(Screen::U1BrowseSpools,0);}
      else {const auto& spool=integrationUi->browseSpools[index];integrationUi->selected=spool.id;integrationUi->confirmation=0;integrationUi->status[0]=0;
        integrationUi->spoolDetailBack=Screen::U1Browse;
        uint32_t rgb=0;integrationUi->selectedColorValid=integrationRgb(spool.color,rgb);integrationUi->selectedColor=rgb;const char* color=integrationUi->selectedColorValid?integrationColorName(rgb):"";
        snprintf(integrationUi->selectedLabel,sizeof(integrationUi->selectedLabel),"#%d  %s\n%s  %s",spool.id,spool.vendor,spool.material,color);
        if(spool.remaining>=0)snprintf(integrationUi->selectedWeight,sizeof(integrationUi->selectedWeight),"%.0f g",spool.remaining);else integrationUi->selectedWeight[0]=0;
        if(integrationUi->spoolmanBrowseFlow){integrationUi->spoolDetailBack=Screen::Spoolman;integrationUi->spoolmanHasTags=false;integrationUi->spoolmanTagUids[0]=0;strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));startIntegrationDisplay("lookup");showScreen(Screen::SpoolmanDetail);}
        else showScreen(Screen::U1SpoolDetail);}
      return;
    case Screen::SpoolmanCancelDetail:
      screenEvent(Screen::Spoolman,0);return;
    case Screen::SpoolmanInfo: showScreen(Screen::SpoolmanInfo);return;
    case Screen::SpoolmanDeleteTags:
      if(integrationUi && integrationUi->spoolmanHasTags)showScreen(Screen::SpoolmanConfirmDeleteTags);
      return;
    case Screen::SpoolmanConfirmDeleteTags:
      if(integrationUi){strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));startIntegrationDisplay("clearTags");}showScreen(Screen::SpoolmanDetail);return;
    case Screen::SpoolmanAssignTag:
      if(integrationUi){integrationUi->spoolmanAssignmentFlow=true;integrationUi->spoolmanBrowseFlow=false;integrationUi->u1AssigningTag=false;integrationUi->spoolmanUidOwnerFound=false;integrationUi->spoolmanOwnerLabel[0]=0;}
      screenEvent(Screen::U1StartFreshTagRead,0);return;
    case Screen::SpoolmanConfirmLink:
      if(integrationUi){strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));if(!startIntegrationDisplay("moveUid"))strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));}
      showScreen(Screen::SpoolmanLinkConfirm);return;
    case Screen::SpoolmanCancelLink:
      lastTagRevision=0;lastReadUid[0]=0;lastRawJson[0]=0;lastReadRecord=boxrfid::TagRecord{};tagLookupForU1=false;tagNotFoundForU1=false;u1WaitingForTag=false;ui::closeU1TagWait();
      if(integrationUi){integrationUi->spoolmanAssignmentFlow=false;integrationUi->u1AssigningTag=false;integrationUi->status[0]=0;}
      showScreen(Screen::SpoolmanDetail);return;
    case Screen::U1ConfirmSpool:
      if(integrationUi && integrationUi->selected>0){
        const char* action=integrationUi->u1AssigningTag?"linkUid":"assign";
        strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));
        if(!startIntegrationDisplay(action,integrationUi->u1Head))strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));
        showScreen(Screen::U1SpoolDetail);
      }return;
    case Screen::IntegrationSpoolToU1:
      if(integrationUi){integrationUi->spoolmanIdLookupFlow=false;integrationUi->spoolmanBrowseFlow=false;integrationUi->spoolmanAssignToU1=true;integrationUi->status[0]=0;startIntegrationDisplay("state");}
      showScreen(Screen::U1);return;
    case Screen::IntegrationSendTag:
      if(integrationUi && index<4) {
        integrationUi->tagHead=index;
        if(lastTagRevision){integrationUi->tagRevision=lastTagRevision;showScreen(Screen::IntegrationTagConfirm);}
        else {u1WaitingForTag=true;ui::showU1TagWait(nfcReady);}
      }
      return;
    case Screen::IntegrationCancelTag:
      if(integrationUi && integrationUi->spoolmanAssignmentFlow){integrationUi->spoolmanAssignmentFlow=false;integrationUi->u1AssigningTag=false;integrationUi->status[0]=0;showScreen(Screen::SpoolmanDetail);return;}
      if(integrationUi)integrationUi->u1AssigningTag=false;
      showScreen(Screen::U1HeadActions);return;
    case Screen::U1StartFreshTagRead:
      if(!integrationUi)return;
      ++lastTagRevision;if(!lastTagRevision)++lastTagRevision;
      lastReadUid[0]=0;lastRawJson[0]=0;lastReadRecord=boxrfid::TagRecord{};
      delete spoolmanDisplayRecord;spoolmanDisplayRecord=nullptr;hasSpoolmanDisplay=false;spoolmanRemainingWeight=-1;
      integrationUi->tagRevision=0;u1WaitingForTag=true;ui::showU1TagWait(nfcReady);return;
    case Screen::U1TagAssign:
      if(integrationUi)integrationUi->u1AssigningTag=true;
      showScreen(Screen::U1TagAssign);return;
    case Screen::U1SendUnlinked:
      if(integrationUi){integrationUi->u1AssigningTag=false;integrationUi->tagRevision=lastTagRevision;showScreen(Screen::IntegrationTagConfirm);}return;
    case Screen::IntegrationDiscardTag:
      lastTagRevision=0;
      lastReadUid[0]=0;lastRawJson[0]=0;lastReadRecord=boxrfid::TagRecord{};
      delete spoolmanDisplayRecord;spoolmanDisplayRecord=nullptr;hasSpoolmanDisplay=false;spoolmanRemainingWeight=-1;spoolmanMatchedId=0;
      tagPopupVisible=false;u1WaitingForTag=false;tagLookupPhase=TagLookupPhase::Idle;
      if(integrationUi){integrationUi->tagRevision=0;integrationUi->confirmation=0;}
      ui::closeResult();ui::closeSpoolmanSearching();
      if(integrationUi && integrationUi->spoolmanAssignmentFlow){integrationUi->spoolmanAssignmentFlow=false;integrationUi->u1AssigningTag=false;integrationUi->status[0]=0;showScreen(Screen::SpoolmanDetail);return;}
      showScreen(Screen::U1HeadActions);return;
    case Screen::IntegrationConfirmTag:
      if(!integrationUi || integrationUi->tagRevision!=lastTagRevision) {showScreen(Screen::U1);return;}
      index=integrationUi->tagHead;target=Screen::IntegrationSendTag;
      break;
    case Screen::IntegrationRefreshU1:
    case Screen::IntegrationAssignHead:
      break;
    case Screen::CloseTagPopup:
      tagPopupVisible = false;
      ui::closeResult();
      showScreen(Screen::Home);
      return;
    case Screen::Home:
      u1SelectingReadTag=false;u1WaitingForTag=false;ui::closeU1TagWait();
      u1SelectionTagRevision=0;
      if(integrationUi){integrationUi->spoolIdLookupPending=false;integrationUi->spoolmanIdLookupFlow=false;integrationUi->spoolmanBrowseFlow=false;integrationUi->spoolmanAssignmentFlow=false;integrationUi->spoolmanAssignToU1=false;integrationUi->u1AssigningTag=false;}
      tagLookupPhase=TagLookupPhase::Idle;ui::closeSpoolmanSearching();
      showScreen(Screen::Home);
      return;
    case Screen::CopyTag:
      if (tagPopupVisible) {
        tagPopupVisible = false;
        ui::closeResult();
        copyLastReadToWrite();
      }
      return;
    case Screen::ToggleAutoRead:
      autoReadEnabled = !autoReadEnabled;
      preferences.begin("boxrfid", false); preferences.putBool("autoRead", autoReadEnabled); preferences.end();
      showScreen(Screen::Home);
      return;
    case Screen::Hotspot:
      hotspotUserRequested = true;
      startHotspot();
      return;
    case Screen::ReconnectWifi: {
      hotspotPopupShown = false;
      ui::closeHotspot();
      if (configuredSsid.isEmpty()) {
        hotspotUserRequested = true;
        WiFi.mode(WIFI_AP);
        startHotspot();
        return;
      }
      if (hotspotActive) {
        dnsServer.stop();
        WiFi.softAPdisconnect(true);
        hotspotActive = false;
      }
      hotspotUserRequested = false;
      offerHotspot = false;
      wifiAttemptAt = millis();
      preferences.begin("boxrfid", true);
      String password = preferences.getString("password", "");
      preferences.end();
      WiFi.disconnect(false, false);
      WiFi.mode(WIFI_STA);
      WiFi.begin(configuredSsid.c_str(), password.c_str());
      showScreen(Screen::WifiDetails);
      return;
    }
    case Screen::WifiDetails:
      showScreen(Screen::WifiDetails);
      return;
    case Screen::DisplaySetup:
      showScreen(Screen::DisplaySetup);
      return;
    case Screen::BrightnessChanged:
      displayBrightness = constrain(index, 10, 100);
      displayDimmed = false;
      lastInteractionAt = millis();
      ledcWrite(BACKLIGHT_CHANNEL, displayBrightness * 255 / 100);
      return;
    case Screen::ContrastChanged:
      displayContrast = constrain(index, 10, 100);
      lv_obj_invalidate(lv_screen_active());
      return;
    case Screen::SaveDisplaySetup:
      preferences.begin("boxrfid", false);
      preferences.putUChar("brightness", displayBrightness);
      preferences.putUChar("contrast", displayContrast);
      preferences.end();
      return;
    case Screen::BrightnessDown: displayBrightness = displayBrightness <= 10 ? 10 : displayBrightness - 10; break;
    case Screen::BrightnessUp: displayBrightness = displayBrightness >= 100 ? 100 : displayBrightness + 10; break;
    case Screen::ContrastDown: displayContrast = displayContrast <= 10 ? 10 : displayContrast - 10; break;
    case Screen::ContrastUp: displayContrast = displayContrast >= 100 ? 100 : displayContrast + 10; break;
    case Screen::ResetDisplay: displayBrightness = 100; displayContrast = 50; break;
    case Screen::ToggleDimming:
      dimEnabled = !dimEnabled;
      if (!dimEnabled) {
        displayDimmed = false;
        ledcWrite(BACKLIGHT_CHANNEL, displayBrightness * 255 / 100);
      }
      preferences.begin("boxrfid", false); preferences.putBool("dimEnabled", dimEnabled); preferences.end();
      lastInteractionAt = millis(); showScreen(Screen::DimmingSetup); return;
    case Screen::CycleDimTimeout:
      if (dimEnabled) dimTimeoutChoice = (dimTimeoutChoice + 1) % 8;
      preferences.begin("boxrfid", false); preferences.putUChar("dimTimeout", dimTimeoutChoice); preferences.end();
      lastInteractionAt = millis(); showScreen(Screen::DimmingSetup); return;
    case Screen::CycleDimPercent: {
      static const uint8_t values[] = {5,10,15,20,25,30,40,50,60,70,80,90};
      uint8_t i = 0; while (i < 11 && values[i] != dimPercent) ++i;
      dimPercent = values[(i + 1) % 12];
      preferences.begin("boxrfid", false); preferences.putUChar("dimPercent", dimPercent); preferences.end();
      showScreen(Screen::DimmingSetup); return;
    }
    case Screen::ToggleHideTag:
      autoHideTagEnabled = !autoHideTagEnabled;
      preferences.begin("boxrfid", false); preferences.putBool("hideTagEnabled", autoHideTagEnabled); preferences.end();
      showScreen(Screen::TagInfoSetup); return;
    case Screen::CycleHideSeconds:
      if (autoHideTagEnabled) tagHideSeconds = tagHideSeconds >= 30 ? 0 : tagHideSeconds == 0 ? 2 : tagHideSeconds + 1;
      preferences.begin("boxrfid", false); preferences.putUChar("hideTagSeconds", tagHideSeconds); preferences.end();
      showScreen(Screen::TagInfoSetup); return;
    case Screen::SelectSettingValue:
      if (currentScreen == Screen::DimTimeoutPicker && index < 7) {
        dimTimeoutChoice = index;
        preferences.begin("boxrfid", false); preferences.putUChar("dimTimeout", dimTimeoutChoice); preferences.end();
        showScreen(Screen::DimmingSetup);
      } else if (currentScreen == Screen::DimPercentPicker) {
        dimPercent = index;
        preferences.begin("boxrfid", false); preferences.putUChar("dimPercent", dimPercent); preferences.end();
        showScreen(Screen::DimmingSetup);
      } else if (currentScreen == Screen::HideSecondsPicker && index >= 2 && index <= 30) {
        tagHideSeconds = index;
        preferences.begin("boxrfid", false); preferences.putUChar("hideTagSeconds", tagHideSeconds); preferences.end();
        showScreen(Screen::TagInfoSetup);
      }
      return;
    case Screen::TagDetails:
      if (tagPopupVisible && tagDetailsEnabled) { tagPopupOpenedAt = millis(); showScreen(Screen::TagDetails); }
      return;
    case Screen::RawTagData:
      if (tagPopupVisible && tagDetailsEnabled && rawDetailsEnabled) showScreen(Screen::RawTagData);
      return;
    case Screen::DetailsPage:
      if (tagPopupVisible) { tagPopupOpenedAt = millis(); showScreen(Screen::TagDetails, index); }
      return;
    case Screen::BackToTagPopup:
      if (tagPopupVisible) { showScreen(Screen::Home); tagPopupOpenedAt = millis();
        const auto color = lastReadRecord.format == boxrfid::TagFormat::QidiMifareClassic
            ? ui::qidiColorById(lastReadRecord.qidiColorId) : ui::ColorChoice{};
        if (lastReadRecord.format == boxrfid::TagFormat::QidiMifareClassic)
          ui::result(lastReadRecord, lastReadUid, color.name, color.rgb, tagDetailsEnabled,hasSpoolmanDisplay?spoolmanDisplayRecord:nullptr,spoolmanRemainingWeight,integrationConfig.u1Enabled);
        else { uint32_t rgb = strtoul(lastReadRecord.colorHex + 1, nullptr, 16); if (strlen(lastReadRecord.colorHex)==9) rgb >>= 8;
          ui::result(lastReadRecord, lastReadUid, nullptr, rgb, tagDetailsEnabled,hasSpoolmanDisplay?spoolmanDisplayRecord:nullptr,spoolmanRemainingWeight,integrationConfig.u1Enabled); }
      }
      return;
    case Screen::Read:
    case Screen::ScanAgain:
      showScreen(Screen::Read);
      scanRequested = nfcReady;
      return;
    case Screen::QidiSelect:
      writeFormat = boxrfid::TagFormat::QidiMifareClassic;
      writeTier = boxrfid::OpenSpoolTier::Unknown;
      writePageIndex = 0;
      qidiSelection = {};
      writeDraft = boxrfid::TagRecord{};
      loadWriteDefaults();
      showScreen(Screen::Write);
      prepareWriteDraft();
      showScreen(Screen::Write);
      return;
      break;
    case Screen::OsBasicSelect:
    case Screen::OsStandardSelect:
    case Screen::OsExtendedSelect:
      writeFormat = boxrfid::TagFormat::OpenSpoolNtag;
      writeTier = target == Screen::OsBasicSelect ? boxrfid::OpenSpoolTier::Basic :
                  target == Screen::OsStandardSelect ? boxrfid::OpenSpoolTier::Standard :
                                                       boxrfid::OpenSpoolTier::Extended;
      writePageIndex = 0;
      openSelection = {};
      writeDraft = boxrfid::TagRecord{};
      loadWriteDefaults();
      showScreen(Screen::Write);
      prepareWriteDraft();
      showScreen(Screen::Write);
      return;
    case Screen::Write:
      // Return to the group from which the picker, editor or review was opened.
      showScreen(Screen::Write, writePageIndex);
      return;
    case Screen::WritePage:
      writePageIndex = index;
      saveWriteDefaults();
      showScreen(Screen::Write, writePageIndex);
      return;
    case Screen::EditField:
      writeEditField = static_cast<ui::Field>(index);
      showScreen(Screen::EditField);
      return;
    case Screen::ColorMethods:
    case Screen::ColorHex:
    case Screen::ColorPicker:
      if (currentScreen == Screen::Write || currentScreen == Screen::ColorMethods)
        if (index <= static_cast<uint8_t>(ui::Field::Extra4)) writeEditField = static_cast<ui::Field>(index);
      showScreen(target);
      return;
    case Screen::ApplyValue: {
      const char* value = ui::editValue();
      if (!value) value = "";
      const bool nozzleMin = writeEditField == ui::Field::NozzleMin;
      const bool nozzleMax = writeEditField == ui::Field::NozzleMax;
      const bool bedMin = writeEditField == ui::Field::BedMin;
      const bool bedMax = writeEditField == ui::Field::BedMax;
      if (nozzleMin || nozzleMax || bedMin || bedMax) {
        if (*value) {
          char* end = nullptr;
          const long parsed = strtol(value, &end, 10);
          const long limit = (nozzleMin || nozzleMax) ? 400 : 130;
          if (!end || *end || parsed < 0 || parsed > limit) {
            ui::showWriteValidationError(tr((nozzleMin || nozzleMax) ? Key::NozzleTempLimit : Key::BedTempLimit));
            return;
          }
          const char* other = nozzleMin ? writeDraft.maxTemp : nozzleMax ? writeDraft.minTemp : bedMin ? writeDraft.bedMaxTemp : writeDraft.bedMinTemp;
          if (*other) {
            const long otherValue = strtol(other, nullptr, 10);
            if ((nozzleMin || bedMin) ? parsed > otherValue : parsed < otherValue) {
              ui::showWriteValidationError(tr(Key::TempRangeInvalid));
              return;
            }
          }
        }
      }
      switch (writeEditField) {
        case ui::Field::Color:
          strlcpy(writeDraft.colorHex, value, sizeof(writeDraft.colorHex));
          customWriteColor = true;
          if (writeFormat == boxrfid::TagFormat::QidiMifareClassic) {
            uint32_t rgb = strtoul(value + (value[0] == '#'), nullptr, 16);
            selection().color = 0;
            for (uint8_t i=0; i<ui::colorCount(writeFormat); ++i)
              if (ui::colorChoice(writeFormat, i).rgb == rgb) { selection().color = i; break; }
          }
          break;
        case ui::Field::NozzleMin: strlcpy(writeDraft.minTemp, value, sizeof(writeDraft.minTemp)); break;
        case ui::Field::NozzleMax: strlcpy(writeDraft.maxTemp, value, sizeof(writeDraft.maxTemp)); break;
        case ui::Field::BedMin: strlcpy(writeDraft.bedMinTemp, value, sizeof(writeDraft.bedMinTemp)); break;
        case ui::Field::BedMax: strlcpy(writeDraft.bedMaxTemp, value, sizeof(writeDraft.bedMaxTemp)); break;
        case ui::Field::Alpha: strlcpy(writeDraft.alpha, value, sizeof(writeDraft.alpha)); break;
        case ui::Field::Weight: strlcpy(writeDraft.weight, value, sizeof(writeDraft.weight)); break;
        case ui::Field::Diameter: strlcpy(writeDraft.diameter, value, sizeof(writeDraft.diameter)); break;
        case ui::Field::Extra1: case ui::Field::Extra2: case ui::Field::Extra3: case ui::Field::Extra4:
          strlcpy(writeDraft.additionalColorHex[static_cast<uint8_t>(writeEditField)-static_cast<uint8_t>(ui::Field::Extra1)], value,
                  sizeof(writeDraft.additionalColorHex[0]));
          compactAdditionalColors();
          break;
        default: break;
      }
      saveWriteDefaults();
      showScreen(Screen::Write, writePageIndex);
      return;
    }
    case Screen::ChooseManufacturer:
      showScreen(target, selection().manufacturer / ui::kItemsPerPage);
      return;
    case Screen::ChooseMaterial:
      showScreen(target, selection().material / ui::kItemsPerPage);
      return;
    case Screen::ChooseColor:
      showScreen(target, selection().color / ui::kItemsPerPage);
      return;
    case Screen::ChooseVariant:
      if (boxrfid::variantCatalog(writeFormat, writeTier).count)
        showScreen(target, selection().variant / ui::kItemsPerPage);
      return;
    case Screen::PickerPage:
      if (currentScreen == Screen::ChooseManufacturer || currentScreen == Screen::ChooseMaterial || currentScreen == Screen::ChooseColor ||
          currentScreen == Screen::ChooseVariant)
        showScreen(currentScreen, index);
      return;
    case Screen::PickItem:
      if (currentScreen == Screen::ChooseManufacturer) {
        if (index >= uiPickerCount) return;
        selection().manufacturer = index;
        strlcpy(writeDraft.brand, uiPickerOptions[index].name, sizeof(writeDraft.brand));
        if (writeFormat == boxrfid::TagFormat::QidiMifareClassic)
          writeDraft.qidiManufacturerId = static_cast<uint8_t>(uiPickerOptions[index].id);
      } else if (currentScreen == Screen::ChooseMaterial && writeFormat == boxrfid::TagFormat::OpenSpoolNtag && index < uiPickerCount) {
        selection().material = index;
        strlcpy(writeDraft.material, uiPickerOptions[index].name, sizeof(writeDraft.material));
      } else if (currentScreen == Screen::ChooseMaterial && index < boxrfid::materialCatalog(writeFormat).count) {
        selection().material = index;
        strlcpy(writeDraft.material, boxrfid::materialCatalog(writeFormat).items[index].name, sizeof(writeDraft.material));
      } else if (currentScreen == Screen::ChooseColor && writeFormat == boxrfid::TagFormat::OpenSpoolNtag && index < uiPickerCount) {
        selection().color = index;
        customWriteColor = false;
        if (writeEditField >= ui::Field::Extra1) {
          const uint8_t slot = static_cast<uint8_t>(writeEditField)-static_cast<uint8_t>(ui::Field::Extra1);
          snprintf(writeDraft.additionalColorHex[slot], sizeof(writeDraft.additionalColorHex[slot]), "#%06lX", static_cast<unsigned long>(uiPickerOptions[index].rgb));
          compactAdditionalColors();
        } else {
          snprintf(writeDraft.colorHex, sizeof(writeDraft.colorHex), "#%06lX", static_cast<unsigned long>(uiPickerOptions[index].rgb));
        }
      } else if (currentScreen == Screen::ChooseColor && index < ui::colorCount(writeFormat)) {
        selection().color = index;
        const auto color = ui::colorChoice(writeFormat, index);
        writeDraft.qidiColorId = color.qidiId;
        snprintf(writeDraft.colorHex, sizeof(writeDraft.colorHex), "#%06lX", static_cast<unsigned long>(color.rgb));
      }
      else if (currentScreen == Screen::ChooseVariant &&
               writeFormat == boxrfid::TagFormat::OpenSpoolNtag && index < uiPickerCount) {
        selection().variant = index;
        strlcpy(writeDraft.subtype, uiPickerOptions[index].name, sizeof(writeDraft.subtype));
      } else if (currentScreen == Screen::ChooseVariant && index < boxrfid::variantCatalog(writeFormat, writeTier).count)
        selection().variant = index;
      else return;
      saveWriteDefaults();
      break;
    case Screen::WriteNow:
      if (currentScreen == Screen::WriteReview) {
        writing = true;
        runWrite();
        writing = false;
      }
      return;
    case Screen::WriteReview:
      prepareWriteDraft();
      if (!writeDraft.brand[0] || !writeDraft.material[0] ||
          (writeFormat == boxrfid::TagFormat::QidiMifareClassic
               ? writeDraft.qidiColorId == 0
               : !writeDraft.colorHex[0])) {
        ui::showWriteValidationError(tr(Key::RequiredFilamentFields));
        return;
      }
      saveWriteDefaults();
      showScreen(target);
      return;
    default:
      showScreen(target);
      return;
  }
  if(target==Screen::IntegrationRefreshU1 || target==Screen::IntegrationAssignHead || target==Screen::IntegrationSendTag) {
    if(!integrationConfig.u1Enabled)return;
    const char* action=target==Screen::IntegrationRefreshU1?"state":target==Screen::IntegrationAssignHead?"assign":"sendTag";
    if(integrationUi && target==Screen::IntegrationAssignHead && integrationUi->selected<=0){strlcpy(integrationUi->status,tr(Key::IntegrationNoSelection),sizeof(integrationUi->status));showScreen(Screen::U1);return;}
    if(integrationUi){strlcpy(integrationUi->status,tr(Key::IntegrationWorking),sizeof(integrationUi->status));if(!startIntegrationDisplay(action,index))strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));}
    showScreen(target==Screen::IntegrationSendTag?Screen::IntegrationTagConfirm:Screen::U1);return;
  }
  if (target == Screen::BrightnessDown || target == Screen::BrightnessUp ||
      target == Screen::ContrastDown || target == Screen::ContrastUp ||
      target == Screen::ResetDisplay) {
    preferences.begin("boxrfid", false); preferences.putUChar("brightness", displayBrightness);
    preferences.putUChar("contrast", displayContrast); preferences.end();
    displayDimmed = false; lastInteractionAt = millis();
    ledcWrite(BACKLIGHT_CHANNEL, displayBrightness * 255 / 100);
    showScreen(Screen::DisplaySetup); return;
  }
  showScreen(Screen::Write, writePageIndex);
}

static uint8_t nearestColorSelection(boxrfid::TagFormat format, uint32_t rgb) {
  uint8_t bestIndex = 0;
  uint32_t minimum = UINT32_MAX;
  for (uint8_t i = 0; i < ui::colorCount(format); ++i) {
    const uint32_t sample = ui::colorChoice(format, i).rgb;
    const int r = int((rgb >> 16) & 255) - int((sample >> 16) & 255);
    const int g = int((rgb >> 8) & 255) - int((sample >> 8) & 255);
    const int b = int(rgb & 255) - int(sample & 255);
    const uint32_t distance = r*r + g*g + b*b;
    if (distance < minimum) { minimum = distance; bestIndex = i; }
  }
  return bestIndex;
}

static void copyLastReadToWrite() {
  writePageIndex = 0;
  writeDraft = lastReadRecord;
  writeFormat = lastReadRecord.format;
  if (writeFormat == boxrfid::TagFormat::OpenSpoolNtag) {
    writeTier = lastReadRecord.openSpoolTier == boxrfid::OpenSpoolTier::Unknown
                  ? boxrfid::OpenSpoolTier::Basic : lastReadRecord.openSpoolTier;
  } else {
    writeTier = boxrfid::OpenSpoolTier::Unknown;
  }

  WriteSelection& selected = selection();
  const auto materials = boxrfid::materialCatalog(writeFormat);
  bool materialFound = false;
  for (uint8_t i = 0; i < materials.count; ++i) {
    const bool match = writeFormat == boxrfid::TagFormat::QidiMifareClassic
                         ? materials.items[i].id == lastReadRecord.qidiMaterialId
                         : strcmp(materials.items[i].name, lastReadRecord.material) == 0;
    if (match) { selected.material = i; materialFound = true; break; }
  }
  if (!materialFound) selected.material = 0;

  uint32_t rgb = 0;
  if (writeFormat == boxrfid::TagFormat::QidiMifareClassic) {
    selected.color = 0;
    for (uint8_t i=0; i<ui::colorCount(writeFormat); ++i)
      if (ui::colorChoice(writeFormat,i).qidiId==lastReadRecord.qidiColorId) { selected.color=i; break; }
  } else {
    if (lastReadRecord.colorHex[0]) {
      const char* hex = lastReadRecord.colorHex + (lastReadRecord.colorHex[0] == '#' ? 1 : 0);
      rgb = strtoul(hex, nullptr, 16);
      if (strlen(hex) == 8) rgb >>= 8;
      selected.color = nearestColorSelection(writeFormat, rgb);
    } else selected.color = 0;
    const auto variants = boxrfid::variantCatalog(writeFormat, writeTier);
    selected.variant = 0;
    for (uint8_t i = 1; i < variants.count; ++i) {
      if (strcmp(variants.at(i), lastReadRecord.subtype) == 0) {
        selected.variant = i;
        break;
      }
    }
  }
  showScreen(Screen::Write);
}

static void prepareWriteDraft() {
  writeDraft.format = writeFormat;
  writeDraft.openSpoolTier = writeTier;
  writeDraft.qidiModel = boxrfid::QidiModel::Plus4;
  writeDraft.hasQidiIds = writeFormat == boxrfid::TagFormat::QidiMifareClassic;

  if (writeFormat == boxrfid::TagFormat::QidiMifareClassic) {
    const auto materials = boxrfid::materialCatalog(writeFormat);
    if (!materials.count) return;
    if (selection().material >= materials.count) selection().material = 0;
    if (selection().color >= ui::colorCount(writeFormat)) selection().color = 0;
    const auto& material = materials.items[selection().material];
    const auto color = ui::colorChoice(writeFormat, selection().color);
    writeDraft.qidiMaterialId = material.id;
    writeDraft.qidiColorId = color.qidiId;
    if (!writeDraft.brand[0]) { writeDraft.qidiManufacturerId = 1; strlcpy(writeDraft.brand, "QIDI", sizeof(writeDraft.brand)); }
    strlcpy(writeDraft.material, material.name, sizeof(writeDraft.material));
    writeDraft.subtype[0] = '\0';
    return;
  }

  if (writeFormat == boxrfid::TagFormat::OpenSpoolNtag) {
    if (!(openSpoolFieldMask & 1)) writeDraft.minTemp[0] = writeDraft.maxTemp[0] = '\0';
    if (!(openSpoolFieldMask & 2)) writeDraft.bedMinTemp[0] = writeDraft.bedMaxTemp[0] = '\0';
    if (!(openSpoolFieldMask & 4)) writeDraft.alpha[0] = '\0';
    if (!(openSpoolFieldMask & 8)) writeDraft.weight[0] = '\0';
    if (!(openSpoolFieldMask & 16)) writeDraft.diameter[0] = '\0'; else strlcpy(writeDraft.diameter,openSpoolDiameter,sizeof(writeDraft.diameter));
    if (!(openSpoolFieldMask & 32)) memset(writeDraft.additionalColorHex, 0, sizeof(writeDraft.additionalColorHex));
    compactAdditionalColors();
  }

  if (writeTier < boxrfid::OpenSpoolTier::Standard) {
    writeDraft.subtype[0] = writeDraft.alpha[0] = writeDraft.minTemp[0] = '\0';
    writeDraft.maxTemp[0] = writeDraft.bedMinTemp[0] = writeDraft.bedMaxTemp[0] = '\0';
  }
  if (writeTier < boxrfid::OpenSpoolTier::Extended) {
    writeDraft.weight[0] = writeDraft.diameter[0] = '\0';
    writeDraft.additionalColorCount = 0;
  }
}

static void runWrite() {
  if (!nfcReady) {
    ui::status(tr(Key::NfcNotFound), true);
    return;
  }
  prepareWriteDraft();
  ui::status(tr(Key::WriteWaiting));
  lv_refr_now(display);
  uint8_t uid[10]={0}, uidLength=0;
  uint32_t started=millis();
  bool found=false;
  while (millis()-started < 8000) {
    if (nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A,uid,&uidLength,50)) { found=true; break; }
    lv_timer_handler();
    delay(5);
  }
  if (!found) {
    ui::status(tr(Key::NoTagFound), true);
    return;
  }
  boxrfid::WriteResult result=boxrfid::writeTag(nfc,uid,uidLength,writeFormat,writeTier,writeDraft);
  if (result.ok()) {
    // The last successfully written values become the next draft's defaults,
    // including values carried over from a copied tag.
    saveWriteDefaults();
    ui::showWriteSuccess();
    Serial.printf("Tag write verified: format=%u uidLength=%u bytes=%u pages=%u\n",static_cast<unsigned>(writeFormat),uidLength,static_cast<unsigned>(result.payloadBytes),static_cast<unsigned>(result.pagesWritten));
  } else {
    char detail[96];
    snprintf(detail, sizeof(detail), tr(Key::WriteError), static_cast<unsigned>(result.error));
    ui::status(detail, true);
    Serial.printf("Tag write failed: error=%u format=%u uidLength=%u\n",static_cast<unsigned>(result.error),static_cast<unsigned>(writeFormat),uidLength);
  }
}
static const char* qidiColor(uint8_t id) {
  return ui::qidiColorById(id).name;
}
static bool readOpenSpoolTag(char* out, size_t outSize, String* brandOut=nullptr, String* materialOut=nullptr, String* subtypeOut=nullptr, String* colorOut=nullptr, boxrfid::TagRecord* recordOut=nullptr, char* rawOut=nullptr, size_t rawSize=0) {
  uint8_t bytes[504]={0};
  size_t bytesRead=0;
  bool ndefComplete=false;
  for(uint8_t page=4;page<=129;page++) {
    if(!nfc.ntag2xx_ReadPage(page,bytes+(page-4)*4)) return false;
    bytesRead+=4;
    size_t pos=0;
    while(pos<bytesRead) {
      uint8_t type=bytes[pos++];
      if(type==0x00)continue;
      if(type==0xFE)return false;
      if(pos>=bytesRead)break;
      size_t len=bytes[pos++];
      if(len==0xFF){if(pos+2>bytesRead)break;len=(size_t(bytes[pos])<<8)|bytes[pos+1];pos+=2;}
      if(pos+len>bytesRead)break;
      if(type==0x03){ndefComplete=true;break;}
      pos+=len;
    }
    if(ndefComplete)break;
  }
  if(!ndefComplete)return false;
  size_t end=bytesRead, offset=0;
  while(offset<end && bytes[offset]!=0x03) {
    uint8_t type=bytes[offset++];
    if(type==0x00) continue;
    if(type==0xFE) return false;
    if(offset>=end) return false;
    size_t len=bytes[offset++];
    if(len==0xFF) { if(offset+2>end)return false; len=(bytes[offset]<<8)|bytes[offset+1]; offset+=2; }
    if(offset+len>end)return false;
    if(type==0x03)break;
    offset+=len;
  }
  if(offset>=end || bytes[offset++]!=0x03 || offset>=end)return false;
  size_t tlvLen=bytes[offset++];
  if(tlvLen==0xFF){if(offset+2>end)return false;tlvLen=(bytes[offset]<<8)|bytes[offset+1];offset+=2;}
  if(offset+tlvLen>end || tlvLen<3)return false;
  uint8_t header=bytes[offset++], typeLen=bytes[offset++];
  bool shortRecord=(header&0x10)!=0;
  size_t payloadLen=0;
  if(shortRecord){if(offset>=end)return false;payloadLen=bytes[offset++];}
  else {if(offset+4>end)return false;payloadLen=(size_t(bytes[offset])<<24)|(size_t(bytes[offset+1])<<16)|(size_t(bytes[offset+2])<<8)|bytes[offset+3];offset+=4;}
  if(offset+typeLen+payloadLen>end || typeLen!=16 || memcmp(bytes+offset,"application/json",16)!=0)return false;
  offset+=typeLen;
  boxrfid::TagRecord record;
  if (rawOut && rawSize) { size_t n = payloadLen < rawSize-1 ? payloadLen : rawSize-1; memcpy(rawOut, bytes+offset, n); rawOut[n] = '\0'; }
  if(boxrfid::decodeOpenSpoolJson(reinterpret_cast<const char*>(bytes+offset),payloadLen,&record)!=boxrfid::DecodeError::None)return false;
  if(recordOut)*recordOut=record;
  const char* brand=record.brand[0]?record.brand:"-"; const char* material=record.material[0]?record.material:"-";
  const char* subtype=record.subtype; const char* color=record.colorHex[0]?record.colorHex:"-";
  if(brandOut)*brandOut=brand;if(materialOut)*materialOut=material;if(subtypeOut)*subtypeOut=subtype;if(colorOut)*colorOut=color;
  if(out && outSize) snprintf(out,outSize,"OpenSpool / Paxx12\nHersteller: %.28s\nMaterial: %.28s\nVariante: %.22s\nFarbe: %.10s",brand,material,subtype,color);
  return true;
}
static void presentTagInformation() {
  ui::closeSpoolmanSearching();
  tagLookupPhase=TagLookupPhase::Idle;
  if(tagLookupForU1 && integrationUi) {
    tagPopupVisible=false;
    if(tagNotFoundForU1){tagNotFoundForU1=false;tagLookupForU1=false;integrationUi->u1AssigningTag=true;showScreen(Screen::U1TagAssign);return;}
    tagLookupForU1=false;
    integrationUi->tagRevision=lastTagRevision;
    showScreen(Screen::IntegrationTagConfirm);
    return;
  }
  tagLookupForU1=false;tagPopupVisible=true;tagPopupOpenedAt=millis();
  uint32_t rgb=0;const char* name=nullptr;
  if(hasSpoolmanDisplay && integrationRgb(spoolmanDisplayRecord->colorHex,rgb)) {
    name=integrationColorName(rgb);if(!name || !*name)name=ui::nearestColorName(rgb);
  } else if(lastReadRecord.format==boxrfid::TagFormat::QidiMifareClassic) {
    auto color=ui::qidiColorById(lastReadRecord.qidiColorId);rgb=color.rgb;name=color.name;
  } else integrationRgb(lastReadRecord.colorHex,rgb);
  ui::result(lastReadRecord,lastReadUid,name,rgb,tagDetailsEnabled,
             hasSpoolmanDisplay?spoolmanDisplayRecord:nullptr,
             hasSpoolmanDisplay?spoolmanRemainingWeight:-1,integrationConfig.u1Enabled);
}

static void showTagPopup(const boxrfid::TagRecord& record, const char* uid) {
  lastReadRecord = record;
  if (++lastTagRevision == 0) ++lastTagRevision;
  strlcpy(lastReadUid, uid ? uid : "", sizeof(lastReadUid));
  hasSpoolmanDisplay=false;spoolmanRemainingWeight=-1;spoolmanMatchedId=0;
  delete spoolmanDisplayRecord;spoolmanDisplayRecord=nullptr;
  tagPopupVisible=false;tagLookupForU1=u1WaitingForTag && integrationUi;
  if(u1WaitingForTag){u1WaitingForTag=false;ui::closeU1TagWait();}
  if (record.format == boxrfid::TagFormat::QidiMifareClassic) {
    const auto color = ui::qidiColorById(record.qidiColorId);
    JsonDocument doc; doc["format"]="QIDI MIFARE Classic"; doc["uid"]=uid;
    doc["material_id"]=record.qidiMaterialId; doc["color_id"]=record.qidiColorId;
    doc["manufacturer_id"]=record.qidiManufacturerId; doc["material"]=record.material;
    doc["manufacturer"]=record.brand; doc["color_name"]=color.name;
    doc["nozzle_min_c"]=record.qidiNozzleMin; doc["nozzle_max_c"]=record.qidiNozzleMax;
    doc["box_min_c"]=record.qidiBoxMin; doc["box_max_c"]=record.qidiBoxMax;
    char blockHex[48] = {}; size_t used = 0;
    for (uint8_t byte : lastQidiBlock) used += snprintf(blockHex + used, sizeof(blockHex) - used, "%s%02X", used ? " " : "", byte);
    doc["raw_block_4_hex"]=blockHex;
    String json; serializeJsonPretty(doc, json); strlcpy(lastRawJson, json.c_str(), sizeof(lastRawJson));
  } else {
    if (!lastRawJson[0]) strlcpy(lastRawJson, "{}", sizeof(lastRawJson));
  }
  // Main-screen Tag lesen shows the decoded tag directly. UID lookups are
  // reserved for U1 and Spoolman assignment flows, which wait for a tag.
  if(!tagLookupForU1 || !integrationConfig.spoolmanEnabled || integrationConfig.spoolmanUrl.isEmpty()){presentTagInformation();return;}
  tagLookupPhase=TagLookupPhase::Queued;
  ui::showSpoolmanSearching();
}

static bool scanAndDisplayTag(uint32_t timeoutMs) {
  uint8_t uid[10] = {};
  uint8_t uidLen = 0;
  if (!nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A, uid, &uidLen, timeoutMs)) return false;

  char uidText[32] = {};
  size_t used = 0;
  for (uint8_t i = 0; i < uidLen && used + 3 < sizeof(uidText); ++i)
    used += snprintf(uidText + used, sizeof(uidText) - used, "%02X%s", uid[i], i + 1 < uidLen ? " " : "");

  boxrfid::TagRecord record{};
  bool decoded = false;
  if (uidLen == 4) {
    uint8_t key[6] = {0xFF,0xFF,0xFF,0xFF,0xFF,0xFF};
    uint8_t block[16] = {};
    if (nfc.mifareclassic_AuthenticateBlock(uid, uidLen, 4, 0, key) &&
        nfc.mifareclassic_ReadDataBlock(4, block)) {
      memcpy(lastQidiBlock, block, sizeof(lastQidiBlock));
      decoded = boxrfid::decodeQidiBlock4(block, sizeof(block), boxrfid::QidiModel::Plus4,
                                          &record) == boxrfid::DecodeError::None;
    }
  } else {
    char details[192];
    decoded = readOpenSpoolTag(details, sizeof(details), nullptr, nullptr, nullptr, nullptr,
                               &record, lastRawJson, sizeof(lastRawJson));
  }

  awaitingTagRemoval = true;
  tagAbsentSince = 0;
  if (decoded) { lastInteractionAt=millis(); displayDimmed=false; ledcWrite(BACKLIGHT_CHANNEL,displayBrightness*255/100); showTagPopup(record, uidText); }
  else if (currentScreen == Screen::Read) ui::status(tr(Key::ScanProblem), true);
  Serial.printf("NFC scan: uid=%s format=%u decoded=%s\n", uidText,
                static_cast<unsigned>(record.format), decoded ? "yes" : "no");
  return true;
}

static void serviceTagLookup() {
  if(tagLookupJob && !tagLookupBusy.load(std::memory_order_acquire)) {
    TagLookupJob* finished=tagLookupJob;tagLookupJob=nullptr;
    if(tagLookupPhase==TagLookupPhase::Running && finished->revision==lastTagRevision) {
      ui::closeSpoolmanSearching();
      if(finished->result==integration::Ok) {
        if(integrationUi && integrationUi->spoolmanAssignmentFlow) {
          const auto& owner=finished->spool;integrationUi->spoolmanUidOwnerFound=true;integrationUi->spoolmanUidOwnerIsTarget=owner.id==integrationUi->selected;
          snprintf(integrationUi->spoolmanOwnerLabel,sizeof(integrationUi->spoolmanOwnerLabel),"#%d  %.42s  /  %.32s",owner.id,owner.name,owner.vendor);
          integrationUi->status[0]=0;tagLookupForU1=false;tagLookupPhase=TagLookupPhase::Idle;
          if(integrationUi->spoolmanUidOwnerIsTarget) {
            integrationUi->spoolmanAssignmentFlow=false;
            showScreen(Screen::SpoolmanDetail);ui::showSpoolmanUidAlreadyAssigned();
          } else {
            showScreen(Screen::SpoolmanLinkConfirm);
          }
          Serial.printf("Spoolman UID already assigned: spool=%d target=%d\n",owner.id,integrationUi->selected);delete finished;return;
        } else {
        spoolmanDisplayRecord=new(std::nothrow) boxrfid::TagRecord(lastReadRecord);
        if(!spoolmanDisplayRecord) finished->result=integration::Transport;
        }
      }
      if(finished->result==integration::Ok && !(integrationUi && integrationUi->spoolmanAssignmentFlow)) {
        const auto& s=finished->spool;
        if(s.vendor[0])strlcpy(spoolmanDisplayRecord->brand,s.vendor,sizeof(spoolmanDisplayRecord->brand));
        if(s.material[0])strlcpy(spoolmanDisplayRecord->material,s.material,sizeof(spoolmanDisplayRecord->material));
        if(s.variant[0])strlcpy(spoolmanDisplayRecord->subtype,s.variant,sizeof(spoolmanDisplayRecord->subtype));
        uint32_t rgb;
        if(integrationRgb(s.color,rgb))snprintf(spoolmanDisplayRecord->colorHex,sizeof(spoolmanDisplayRecord->colorHex),"#%s",s.color+(s.color[0]=='#'));
        spoolmanRemainingWeight=s.remaining;spoolmanMatchedId=s.id;hasSpoolmanDisplay=true;
        presentTagInformation();
      } else {
        if(integrationUi && integrationUi->spoolmanAssignmentFlow && finished->result==integration::UidNotFound) {
          integrationUi->spoolmanUidOwnerFound=false;integrationUi->spoolmanUidOwnerIsTarget=false;integrationUi->spoolmanOwnerLabel[0]=0;integrationUi->status[0]=0;
          tagLookupForU1=false;tagLookupPhase=TagLookupPhase::Idle;showScreen(Screen::SpoolmanLinkConfirm);
          Serial.printf("Spoolman UID lookup for selected-spool link: result=%d\n",finished->result);delete finished;return;
        }
        if(integrationUi && integrationUi->spoolmanAssignmentFlow) {
          integrationUi->spoolmanAssignmentFlow=false;strlcpy(integrationUi->status,tr(Key::SpoolmanLookupError),sizeof(integrationUi->status));
          tagLookupForU1=false;tagLookupPhase=TagLookupPhase::Idle;showScreen(Screen::SpoolmanDetail);
          Serial.printf("Spoolman UID lookup for selected-spool link: result=%d\n",finished->result);delete finished;return;
        }
        tagLookupPhase=TagLookupPhase::Notice;tagLookupNoticeAt=millis();
        if(finished->result==integration::UidNotFound){tagNotFoundForU1=tagLookupForU1;ui::showSpoolmanNotFound();}
        else ui::showSpoolmanLookupError(finished->result==integration::UidAmbiguous);
      }
      Serial.printf("Spoolman UID lookup: result=%d\n",finished->result);
    }
    delete finished;
  }
  if(tagLookupPhase==TagLookupPhase::Notice && uint32_t(millis()-tagLookupNoticeAt)>=3000)presentTagInformation();
  if(tagLookupPhase!=TagLookupPhase::Queued || tagLookupJob || tagLookupBusy.load() || integrationBusy.load())return;
  tagLookupJob=new(std::nothrow) TagLookupJob;
  if(!tagLookupJob){ui::closeSpoolmanSearching();tagLookupPhase=TagLookupPhase::Notice;tagLookupNoticeAt=millis();ui::showSpoolmanLookupError();return;}
  tagLookupJob->config=integrationConfig;tagLookupJob->revision=lastTagRevision;
  strlcpy(tagLookupJob->uid,lastReadUid,sizeof(tagLookupJob->uid));
  tagLookupPhase=TagLookupPhase::Running;tagLookupBusy.store(true,std::memory_order_release);
  if(xTaskCreatePinnedToCore(tagLookupWorker,"spool-uid",8192,nullptr,1,nullptr,0)!=pdPASS){
    tagLookupBusy.store(false);delete tagLookupJob;tagLookupJob=nullptr;
    ui::closeSpoolmanSearching();tagLookupPhase=TagLookupPhase::Notice;tagLookupNoticeAt=millis();ui::showSpoolmanLookupError();
  }
}
static void sendErrorJson(int status, Key key, int code=0) {
  JsonDocument result;
  result["error"]=tr(key);
  if (code) result["code"]=code;
  String body;
  serializeJson(result,body);
  server.send(status,"application/json",body);
}

static void catalogChanged() {
  qidiSelection={};
  if (writeFormat!=boxrfid::TagFormat::QidiMifareClassic) return;
  if (currentScreen==Screen::Write || currentScreen==Screen::WriteReview ||
      currentScreen==Screen::ChooseMaterial || currentScreen==Screen::ChooseColor) {
    prepareWriteDraft();
    showScreen(Screen::Write);
  }
}

static int importCatalog(const uint8_t* data,size_t n) {
  switch (boxrfid::qidiCfgImport(reinterpret_cast<const char*>(data),n)) {
    case boxrfid::CfgResult::Ok: catalogChanged(); return 0;
    case boxrfid::CfgResult::NoMemory: return 503;
    case boxrfid::CfgResult::Storage: return 507;
    default: return 422;
  }
}
static void cfgError(int code, int http=0) {
  Key key=code==413?Key::QidiLimit:code==503?Key::QidiMemory:code==507?Key::QidiStorage:
          code==422?Key::QidiInvalid:code==409?Key::CatalogBusy:code==500?Key::CatalogSaveFailed:
          code==502?(http>0?Key::QidiHttp:Key::QidiOffline):Key::QidiMissing;
  sendErrorJson(code,key,http);
}

// Only the main loop touches Preferences, SD, LVGL and the active catalog.
// A closed browser tab cannot leave an unconsumed download in RAM.
static void finishQidiJob() {
  if (qidiJobState!=Job::Received) return;
  qidiJobError=0;
  if (qidiJobHttpCode!=200) {
    qidiJobError=(qidiJobHttpCode==413 || qidiJobHttpCode==503)?qidiJobHttpCode:502;
  } else if (qidiJobInstall) {
    qidiJobError=importCatalog(qidiJobBuffer,qidiJobLength);
  } else if (!boxrfid::qidiCfgValidate(reinterpret_cast<const char*>(qidiJobBuffer),qidiJobLength)) {
    qidiJobError=422;
  } else {
    bool saved=preferences.begin("boxrfid",false);
    if (saved) {
      if (preferences.getString("qidiHost","")!=qidiJobAddress) preferences.putString("qidiHost",qidiJobAddress);
      saved=preferences.getString("qidiHost","")==qidiJobAddress;
      preferences.end();
    }
    if (saved) strlcpy(qidiVerifiedAddress,qidiJobAddress,sizeof(qidiVerifiedAddress));
    else qidiJobError=500;
  }
  Serial.printf("QIDI HTTP %d, bytes=%u, error=%d\n",qidiJobHttpCode,unsigned(qidiJobLength),qidiJobError);
  free(qidiJobBuffer);
  qidiJobBuffer=nullptr;
  qidiJobLength=0;
  qidiJobState=Job::Finished;
}

static void requestPrinter(bool install) {
  if (qidiBusy()) return cfgError(409);
  char url[220],address[129];
  if (!normalizeQidiPrinterAddress(server.arg("url"),url,address)) return sendErrorJson(400,Key::QidiAddress);
  if (WiFi.status()!=WL_CONNECTED) return cfgError(502);
  if (install && strcmp(address,qidiVerifiedAddress)!=0) return sendErrorJson(409,Key::QidiTestFirst);
  if (!install) qidiVerifiedAddress[0]=0;
  if (!startQidiPrinterJob(address,install)) return cfgError(503);
  server.send(202,"application/json",String("{\"job\":")+qidiJobId+"}");
}

static void receiveCfg() {
  if (!server.header("Content-Type").startsWith("multipart/form-data")) return;
  auto& upload=server.upload();
  if (upload.status==UPLOAD_FILE_START) {
    free(qidiUploadBuffer);
    qidiUploadBuffer=nullptr;
    qidiUploadComplete=false;
    qidiUploadLength=0;
    const size_t size=server.clientContentLength();
    qidiUploadCapacity=std::min(size,boxrfid::kQidiCfgMaxBytes);
    qidiUploadError=qidiBusy()?409:upload.name!="cfg" || !size?400:size>boxrfid::kQidiCfgMaxBytes+2048?413:0;
    if (!qidiUploadError) {
      qidiUploadBuffer=static_cast<uint8_t*>(malloc(qidiUploadCapacity));
      if (!qidiUploadBuffer) qidiUploadError=503;
    }
  } else if (upload.status==UPLOAD_FILE_WRITE && !qidiUploadError) {
    if (!qidiUploadBuffer || upload.currentSize>qidiUploadCapacity-qidiUploadLength) qidiUploadError=413;
    else {
      memcpy(qidiUploadBuffer+qidiUploadLength,upload.buf,upload.currentSize);
      qidiUploadLength+=upload.currentSize;
    }
  } else if (upload.status==UPLOAD_FILE_END) {
    qidiUploadComplete=qidiUploadLength && qidiUploadLength==upload.totalSize;
  } else if (upload.status==UPLOAD_FILE_ABORTED) {
    free(qidiUploadBuffer);
    qidiUploadBuffer=nullptr;
    qidiUploadComplete=false;
    qidiUploadError=0;
  }
}


static const char* const OS_MANUFACTURERS[] = {"Generic","Snapmaker","SUNLU","eSun","Jayo","QIDI","Bambu Lab","Polymaker","TECBEARS","GIANTARM","HATCHBOX","Overture","Prusament","TINMORRY","Kingroon","Elegoo","Creality","Deeplee","ANYCUBIC","FLASHFORGE","CC3D","ZIRO"};
static const char* const OS_MATERIALS[] = {"PLA","PETG","ABS","ASA","TPU","PA","PA12","PC","PEEK","PVA","HIPS","PCTG","PLA-CF","PETG-CF","PA-CF"};
static const char* const OS_VARIANTS[] = {"Basic","Matte","SnapSpeed","Silk","Support","HF","95A","95A HF"};
static const char* catalogKey(const char* kind) { return !strcmp(kind,"manufacturers")?"osBrands":!strcmp(kind,"materials")?"osMats":!strcmp(kind,"variants")?"osVars":!strcmp(kind,"colors")?"osColors":nullptr; }
static const char* catalogPath(const char* kind) { const char* key=catalogKey(kind);static char path[24];if(!key)return nullptr;snprintf(path,sizeof(path),"/%s.json",key);return path; }
static bool makeDefaultCatalog(const char* kind, JsonDocument& doc) {
  JsonArray items=doc["items"].to<JsonArray>();
  const char* const* names=nullptr; size_t count=0;
  if(!strcmp(kind,"manufacturers")){names=OS_MANUFACTURERS;count=sizeof(OS_MANUFACTURERS)/sizeof(*OS_MANUFACTURERS);}
  else if(!strcmp(kind,"materials")){names=OS_MATERIALS;count=sizeof(OS_MATERIALS)/sizeof(*OS_MATERIALS);}
  else if(!strcmp(kind,"variants")){names=OS_VARIANTS;count=sizeof(OS_VARIANTS)/sizeof(*OS_VARIANTS);}
  else if(!strcmp(kind,"colors")){count=ui::colorCount(boxrfid::TagFormat::OpenSpoolNtag);}
  else return false;
  for(size_t i=0;i<count;i++){
    JsonObject item=items.add<JsonObject>();
    if(!strcmp(kind,"colors")){auto c=ui::colorChoice(boxrfid::TagFormat::OpenSpoolNtag,i);char hex[8];snprintf(hex,sizeof(hex),"#%06lX",static_cast<unsigned long>(c.rgb));item["name"]=c.name;item["hex"]=hex;}
    else {item["name"]=names[i];item["id"]=i;}
  }
  return true;
}
static bool loadCatalog(const char* kind, JsonDocument& doc) {
  const char* key=catalogKey(kind);if(!key)return false;
  const char* path=catalogPath(kind);char backup[32];snprintf(backup,sizeof(backup),"/%s.bak",key);
  if(!SPIFFS.exists(path)&&SPIFFS.exists(backup))SPIFFS.rename(backup,path);
  File file=SPIFFS.open(path,FILE_READ);
  if(file){const bool valid=deserializeJson(doc,file)==DeserializationError::Ok&&doc["items"].is<JsonArray>();file.close();if(valid)return true;doc.clear();}
  preferences.begin("boxrfid",true);String saved=preferences.getString(key,"");preferences.end();
  if(saved.length()&&deserializeJson(doc,saved)==DeserializationError::Ok&&doc["items"].is<JsonArray>())return true;
  doc.clear();return makeDefaultCatalog(kind,doc);
}
static bool saveCatalog(const char* kind,const JsonDocument& doc) {
  const char* key=catalogKey(kind);const char* path=catalogPath(kind);if(!key||!path)return false;
  String saved;serializeJson(doc,saved);
  char temporary[32],backup[32];snprintf(temporary,sizeof(temporary),"/%s.tmp",key);snprintf(backup,sizeof(backup),"/%s.bak",key);
  File file=SPIFFS.open(temporary,FILE_WRITE);if(!file)return false;
  const size_t written=file.print(saved);file.flush();file.close();
  if(written!=saved.length()){SPIFFS.remove(temporary);return false;}
  if(!SPIFFS.exists(path)&&SPIFFS.exists(backup))SPIFFS.rename(backup,path);
  bool movedOld=false;
  if(SPIFFS.exists(path)){
    if(SPIFFS.exists(backup)&&!SPIFFS.remove(backup)){SPIFFS.remove(temporary);return false;}
    if(!SPIFFS.rename(path,backup)){SPIFFS.remove(temporary);return false;}
    movedOld=true;
  }
  if(!SPIFFS.rename(temporary,path)){
    SPIFFS.remove(temporary);if(movedOld)SPIFFS.rename(backup,path);return false;
  }
  if(movedOld)SPIFFS.remove(backup);
  if(preferences.begin("boxrfid",false)){preferences.remove(key);preferences.end();}
  return true;
}
struct CatalogColorOrder { uint16_t hue; uint8_t saturation; uint8_t value; };
static CatalogColorOrder catalogColorOrder(uint32_t rgb) {
  const int r=(rgb>>16)&255,g=(rgb>>8)&255,b=rgb&255;
  const int high=std::max(r,std::max(g,b)),low=std::min(r,std::min(g,b)),delta=high-low;
  float hue=360.0f;
  if(delta){if(high==r)hue=60.0f*float(g-b)/delta;else if(high==g)hue=60.0f*(float(b-r)/delta+2.0f);else hue=60.0f*(float(r-g)/delta+4.0f);if(hue<0)hue+=360.0f;}
  return {static_cast<uint16_t>(hue*100.0f),static_cast<uint8_t>(high?delta*255/high:0),static_cast<uint8_t>(high)};
}
static uint8_t copyOptions(const char* kind) {
  JsonDocument doc;
  if (!loadCatalog(kind, doc) || !doc["items"].is<JsonArray>()) return 0;
  JsonArrayConst items = doc["items"].as<JsonArrayConst>();
  uint8_t count = 0;
  for (JsonObjectConst item : items) {
    if (count >= 48) break;
    strlcpy(uiPickerOptions[count].name, item["name"] | "", sizeof(uiPickerOptions[count].name));
    uiPickerOptions[count].id = item["id"] | count;
    const char* hex = item["hex"] | "#000000";
    uiPickerOptions[count].rgb = strlen(hex) == 7 ? strtoul(hex + 1, nullptr, 16) : 0;
    ++count;
  }
  for(uint8_t i=1;i<count;i++){
    ui::PickerOption current=uiPickerOptions[i];
    uint8_t j=i;
    while(j>0){
      bool move=false;
      if(!strcmp(kind,"colors")){const auto a=catalogColorOrder(uiPickerOptions[j-1].rgb),b=catalogColorOrder(current.rgb);move=a.hue>b.hue||(a.hue==b.hue&&(a.value<b.value||(a.value==b.value&&a.saturation<b.saturation)));}
      else move=uiPickerOptions[j-1].id>current.id;
      if(!move)break;uiPickerOptions[j]=uiPickerOptions[j-1];--j;
    }
    uiPickerOptions[j]=current;
  }
  return count;
}
static void populateWriteView(ui::View& view, Screen page) {
  view.editField = writeEditField;
  if (page == Screen::ChooseManufacturer && writeFormat == boxrfid::TagFormat::OpenSpoolNtag) {
    uiPickerCount = copyOptions("manufacturers");
    view.manufacturers = uiPickerOptions;
    view.manufacturerCount = uiPickerCount;
    for (uint8_t i=0; i<uiPickerCount; ++i) if (writeDraft.brand[0] && !strcmp(uiPickerOptions[i].name, writeDraft.brand)) {
      selection().manufacturer = i; break;
    }
    view.manufacturerIndex = selection().manufacturer;
  } else if (page == Screen::ChooseManufacturer) {
    uint8_t count = 0;
    strlcpy(uiPickerOptions[count].name,"QIDI",sizeof(uiPickerOptions[count].name)); uiPickerOptions[count].id=1; ++count;
    strlcpy(uiPickerOptions[count].name,"Generic",sizeof(uiPickerOptions[count].name)); uiPickerOptions[count].id=0; ++count;
    if (boxrfid::qidiCfgUsingCustom()) {
      for (uint16_t id=0; id<256 && count<48; ++id) {
        const auto* vendor = boxrfid::qidiCfgVendor(static_cast<uint8_t>(id));
        if (!vendor || vendor->id==0 || vendor->id==1) continue;
        strlcpy(uiPickerOptions[count].name, vendor->name, sizeof(uiPickerOptions[count].name));
        uiPickerOptions[count].id = vendor->id; uiPickerOptions[count].rgb = 0; ++count;
      }
    }
    uiPickerCount = view.manufacturerCount = count;
    view.manufacturers = uiPickerOptions;
    for (uint8_t i=0; i<count; ++i) if (writeDraft.qidiManufacturerId == uiPickerOptions[i].id) {
      selection().manufacturer = i; break;
    }
    view.manufacturerIndex = selection().manufacturer;
  } else if (page == Screen::ChooseMaterial && writeFormat == boxrfid::TagFormat::OpenSpoolNtag) {
    uiPickerCount = view.openMaterialCount = copyOptions("materials");
    view.openMaterials = uiPickerOptions;
  } else if (page == Screen::ChooseVariant && writeFormat == boxrfid::TagFormat::OpenSpoolNtag) {
    uiPickerCount = view.openVariantCount = copyOptions("variants");
    view.openVariants = uiPickerOptions;
  } else if (page == Screen::ChooseColor && writeFormat == boxrfid::TagFormat::OpenSpoolNtag) {
    uiPickerCount = view.openColorCount = copyOptions("colors");
    view.openColors = uiPickerOptions;
  }
  if (writeFormat == boxrfid::TagFormat::OpenSpoolNtag) {
    const char* hex = page == Screen::ChooseColor && writeEditField >= ui::Field::Extra1
      ? writeDraft.additionalColorHex[static_cast<uint8_t>(writeEditField)-static_cast<uint8_t>(ui::Field::Extra1)]
      : writeDraft.colorHex;
    if (page == Screen::ChooseColor) {
      // Only highlight a real color match, including when a custom HEX or
      // additional color is being edited. Reuse the already loaded catalog.
      view.colorIndex = UINT8_MAX;
      const char* digits = *hex == '#' ? hex + 1 : hex;
      if (*digits) {
        uint32_t rgb = strtoul(digits, nullptr, 16);
        if (strlen(digits) == 8) rgb >>= 8;
        for (uint8_t i = 0; i < view.openColorCount; ++i) {
          if (view.openColors[i].rgb == rgb) { view.colorIndex = i; break; }
        }
      }
      return;
    }
    strlcpy(writeColorCaption, hex, sizeof(writeColorCaption));
    if (*hex) {
      JsonDocument doc;
      if (loadCatalog("colors", doc)) {
        const char* normalized = hex[0] == '#' ? hex + 1 : hex;
        for (JsonObjectConst item : doc["items"].as<JsonArrayConst>()) {
          const char* candidate = item["hex"] | "";
          if (candidate[0] == '#' && !strcasecmp(candidate + 1, normalized)) {
            strlcpy(writeColorCaption, item["name"] | hex, sizeof(writeColorCaption));
            break;
          }
        }
      }
    }
    view.colorCaption = writeColorCaption;
  } else {
    const auto c = ui::colorChoice(writeFormat, selection().color);
    strlcpy(writeColorCaption, c.name, sizeof(writeColorCaption));
    view.colorCaption = writeColorCaption;
  }
}
static void sendCatalog(const char* kind,int status=200) {
  JsonDocument doc;if(!loadCatalog(kind,doc)){server.send(400,"application/json","{\"error\":\"Unknown catalog\"}");return;}
  String body;serializeJson(doc,body);server.send(status,"application/json",body);
}
static void updateCatalog() {
  JsonDocument req;if(deserializeJson(req,server.arg("plain"))){server.send(400,"application/json","{\"error\":\"Invalid JSON\"}");return;}
  const char* format=req["format"]|"";const char* kind=req["kind"]|"";const char* action=req["action"]|"";
  if(strcmp(format,"openspool")){server.send(400,"application/json","{\"error\":\"Unsupported catalog\"}");return;}
  const char* key=catalogKey(kind);JsonDocument doc;if(!key||!loadCatalog(kind,doc)){server.send(400,"application/json","{\"error\":\"Unknown catalog\"}");return;}
  if(!strcmp(action,"reset")){const char* path=catalogPath(kind);char backup[32];snprintf(backup,sizeof(backup),"/%s.bak",key);bool ok=true;if(SPIFFS.exists(path)&&!SPIFFS.remove(path))ok=false;if(SPIFFS.exists(backup)&&!SPIFFS.remove(backup))ok=false;if(preferences.begin("boxrfid",false)){preferences.remove(key);preferences.end();}if(!ok)return server.send(507,"application/json","{\"error\":\"Storage failed\"}");return server.send(200,"application/json","{\"ok\":true}");}
  JsonArray items=doc["items"].as<JsonArray>();const int index=req["index"]| -1;
  if(!strcmp(action,"delete")){if(index<0||index>=items.size())return server.send(400,"application/json","{\"error\":\"Invalid index\"}");items.remove(index);}
  else if(!strcmp(action,"add")||!strcmp(action,"edit")){
    const char* name=req["name"]|"";if(!*name||strlen(name)>47)return server.send(400,"application/json","{\"error\":\"Invalid name\"}");
    if(!strcmp(action,"edit")&&(index<0||index>=items.size()))return server.send(400,"application/json","{\"error\":\"Invalid index\"}");
    for(size_t i=0;i<items.size();i++)if(i!=static_cast<size_t>(index)&&!strcasecmp(items[i]["name"]|"",name))return server.send(409,"application/json","{\"error\":\"Duplicate name\"}");
    const bool hasId=strcmp(kind,"colors")!=0;
    if(hasId&&!req["id"].is<uint16_t>())return server.send(400,"application/json","{\"error\":\"Invalid ID\"}");
    if(hasId){const uint16_t id=req["id"].as<uint16_t>();for(size_t i=0;i<items.size();i++)if(i!=static_cast<size_t>(index)&&items[i]["id"].is<uint16_t>()&&items[i]["id"].as<uint16_t>()==id)return server.send(409,"application/json","{\"error\":\"Duplicate ID\"}");}
    JsonObject item;if(!strcmp(action,"add"))item=items.add<JsonObject>();else item=items[index].as<JsonObject>();
    item["name"]=name;if(hasId)item["id"]=req["id"].as<uint16_t>();
    if(!strcmp(kind,"colors")){const char* hex=req["hex"]|"";if(strlen(hex)!=7||hex[0]!='#')return server.send(400,"application/json","{\"error\":\"Invalid color\"}");item["hex"]=hex;}
  } else return server.send(400,"application/json","{\"error\":\"Unknown action\"}");
  if(!saveCatalog(kind,doc))return server.send(507,"application/json","{\"error\":\"Storage failed\"}");
  server.send(200,"application/json","{\"ok\":true}");
}

static void routes() {
  const char* headers[]={"Content-Type","X-SD-Confirm","Accept-Encoding"};
  server.collectHeaders(headers,3);
  server.on("/",HTTP_GET,[]{
    server.sendHeader("Vary", "Accept-Encoding");
    String accepted = server.header("Accept-Encoding");
    accepted.toLowerCase();
    if (accepted.length()) {
      bool gzipAllowed = false, wildcardAllowed = false, gzipSpecified = false;
      int pos = 0;
      while (pos < static_cast<int>(accepted.length())) {
        int end = accepted.indexOf(',', pos);
        if (end < 0) end = accepted.length();
        String item = accepted.substring(pos, end); item.trim();
        int semicolon = item.indexOf(';');
        String encoding = semicolon < 0 ? item : item.substring(0, semicolon);
        encoding.trim();
        float quality = 1.0f;
        if (semicolon >= 0) {
          String params = item.substring(semicolon + 1); params.trim();
          if (params.startsWith("q=")) quality = params.substring(2).toFloat();
        }
        if (encoding == "gzip") { gzipSpecified = true; gzipAllowed = quality > 0; }
        else if (encoding == "*") wildcardAllowed = quality > 0;
        pos = end + 1;
      }
      if (!(gzipSpecified ? gzipAllowed : wildcardAllowed)) {
        server.send(406, "text/plain", "This interface requires gzip support.");
        return;
      }
    }
    server.sendHeader("Content-Encoding", "gzip");
    server.send_P(200, "text/html; charset=utf-8",
                  reinterpret_cast<PGM_P>(BOXRFID_WEB_DASHBOARD_GZIP),
                  sizeof(BOXRFID_WEB_DASHBOARD_GZIP));
  });
  server.on("/wifi",HTTP_GET,[]{
    server.sendHeader("Location","/#system");
    server.send(302,"text/plain","");
  });
  server.on("/setup",HTTP_GET,[]{server.sendHeader("Location","/#settings");server.send(302,"text/plain","");});
  server.on("/api/wifi/scan",HTTP_GET,[]{
    const String wanted = server.arg("ssid");
    if (wifiRoamScanPending) {
      const uint32_t started = millis();
      while (WiFi.scanComplete() == WIFI_SCAN_RUNNING && millis() - started < 15000) delay(50);
      if (WiFi.scanComplete() == WIFI_SCAN_RUNNING) { server.send(503); return; }
      wifiRoamScanPending = false;
    }
    int n = WiFi.scanComplete();
    if (n < 0) n = WiFi.scanNetworks(false, true);
    if (n < 0) { server.send(503); return; }
    JsonDocument doc;
    JsonArray entries = doc.to<JsonArray>();
    for (int i = 0; i < n; ++i) {
      const String name = WiFi.SSID(i);
      if (name.isEmpty() || (!wanted.isEmpty() && name != wanted)) continue;
      // Group the network picker by SSID. For a specific network list every AP.
      bool duplicate = false;
      if (wanted.isEmpty()) {
        for (JsonObjectConst item : entries) {
          if (String(item["ssid"] | "") == name) { duplicate = true; break; }
        }
      }
      if (duplicate) continue;
      JsonObject item = entries.add<JsonObject>();
      item["ssid"] = name;
      item["bssid"] = WiFi.BSSIDstr(i);
      item["rssi"] = WiFi.RSSI(i);
    }
    WiFi.scanDelete();
    String body;
    serializeJson(entries, body);
    server.send(200, "application/json", body);
  });
  server.on("/api/wifi/info",HTTP_GET,[]{JsonDocument d;bool c=WiFi.status()==WL_CONNECTED;d["connected"]=c;d["ssid"]=c?WiFi.SSID():configuredSsid;d["bssid"]=configuredBssid;d["currentBssid"]=c?WiFi.BSSIDstr():"";d["rssi"]=c?WiFi.RSSI():0;String b;serializeJson(d,b);server.send(200,"application/json",b);});
  server.on("/api/wifi/join",HTTP_POST,[]{String ssid=server.arg("ssid"),pw=server.arg("password");ssid.trim();if(ssid.isEmpty()){server.send(400,"text/plain","SSID fehlt");return;}configuredSsid=ssid;configuredBssid="";preferences.begin("boxrfid",false);preferences.putString("ssid",ssid);preferences.putString("password",pw);preferences.putString("bssid","");preferences.end();WiFi.mode(WIFI_STA);WiFi.disconnect(false,false);WiFi.begin(ssid.c_str(),pw.c_str());wifiAttemptAt=millis();server.send(200,"text/plain; charset=utf-8","WLAN gespeichert. Verbindung wird hergestellt.");});
  server.on("/api/wifi/bssid",HTTP_POST,[]{String b=server.arg("bssid");uint8_t raw[6];if(!b.isEmpty()&&sscanf(b.c_str(),"%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",&raw[0],&raw[1],&raw[2],&raw[3],&raw[4],&raw[5])!=6){server.send(400,"text/plain","Ungültige BSSID");return;}configuredBssid=b;preferences.begin("boxrfid",false);preferences.putString("bssid",b);String pw=preferences.getString("password","");preferences.end();if(WiFi.status()==WL_CONNECTED)wifiNextRoamScan=millis()+2000;server.send(200,"text/plain; charset=utf-8","Zugangspunkt gespeichert. Verbindung wird aktualisiert.");});
  server.on("/api/status",HTTP_GET,[]{JsonDocument d;d["wifi"]=WiFi.status()==WL_CONNECTED?"connected":hotspotActive?"setup":"connecting";d["ip"]=(hotspotActive?WiFi.softAPIP():WiFi.localIP()).toString();d["pn532"]=nfcReady;d["version"]=BOXRFID_VERSION;d["build"]=BOXRFID_BUILD_NUMBER;String json;serializeJson(d,json);server.sendHeader("Cache-Control","no-store");server.send(200,"application/json",json);});
  server.on("/api/integration/settings",HTTP_GET,[]{
    JsonDocument d; d["spoolmanUrl"]=integrationConfig.spoolmanUrl;
    d["u1Host"]=integrationConfig.u1Host; d["u1Port"]=integrationConfig.u1Port;
    d["u1Enabled"]=integrationConfig.u1Enabled; d["spoolmanEnabled"]=integrationConfig.spoolmanEnabled;
    String body; serializeJson(d,body); server.send(200,"application/json",body);
  });
  server.on("/api/integration/settings",HTTP_POST,[]{
    if(integrationBusy.load() || tagLookupBusy.load() || tagLookupPhase!=TagLookupPhase::Idle) {server.send(409,"text/plain","Busy");return;}
    JsonDocument d; if(deserializeJson(d,server.arg("plain"))) {server.send(400,"text/plain","Invalid JSON");return;}
    String url=d["spoolmanUrl"]|"", host=d["u1Host"]|""; url.trim(); host.trim();
    int port=d["u1Port"]|7125;
    bool u1Enabled=d["u1Enabled"]|true, spoolmanEnabled=d["spoolmanEnabled"]|true;
    if(url.length()>150 || host.length()>63 || port<1 || port>65535 ||
       (url.length() && (!url.startsWith("http://") || url.indexOf('@')>=0 || url.indexOf(' ')>=0 || url.indexOf('#')>=0)) ||
       host.indexOf('/')>=0 || host.indexOf('@')>=0 || host.indexOf(' ')>=0 || host.indexOf('#')>=0) {
      server.send(400,"text/plain","Invalid address");return;
    }
    File f=SPIFFS.open("/integration.tmp",FILE_WRITE);
    if(!f || serializeJson(d,f)==0){if(f)f.close();server.send(507,"text/plain","Storage failed");return;}
    f.close();
    if(SPIFFS.exists("/integration.bak"))SPIFFS.remove("/integration.bak");
    bool old=SPIFFS.exists("/integration.json");
    if((old && !SPIFFS.rename("/integration.json","/integration.bak")) || !SPIFFS.rename("/integration.tmp","/integration.json")) {
      if(old && !SPIFFS.exists("/integration.json"))SPIFFS.rename("/integration.bak","/integration.json");
      server.send(507,"text/plain","Storage failed");return;
    }
    if(old)SPIFFS.remove("/integration.bak");
    integrationConfig.spoolmanUrl=url; integrationConfig.u1Host=host; integrationConfig.u1Port=port;
    integrationConfig.u1Enabled=u1Enabled; integrationConfig.spoolmanEnabled=spoolmanEnabled;
    integrationUiRefreshPending=true;
    server.send(200,"application/json","{\"ok\":true}");
  });
  server.on("/api/integration/job",HTTP_POST,[]{
    if(integrationBusy.load(std::memory_order_acquire) || tagLookupBusy.load(std::memory_order_acquire) || tagLookupPhase!=TagLookupPhase::Idle || (integrationJob && integrationJob->displayRequest && !integrationJob->applied)) {server.send(409,"text/plain","Busy");return;}
    JsonDocument d; if(deserializeJson(d,server.arg("plain"))) {server.send(400,"text/plain","Invalid JSON");return;}
    const char* action=d["action"]|"";
    if(strcmp(action,"health") && strcmp(action,"spools") && strcmp(action,"state") && strcmp(action,"assign") && strcmp(action,"sendTag") && strcmp(action,"useSpool") && strcmp(action,"vendors") && strcmp(action,"materials") && strcmp(action,"colors") && strcmp(action,"lookup")) {server.send(400,"text/plain","Invalid action");return;}
    if((!integrationConfig.u1Enabled && (!strcmp(action,"state") || !strcmp(action,"assign") || !strcmp(action,"sendTag"))) || (!integrationConfig.spoolmanEnabled && (!strcmp(action,"health") || !strcmp(action,"spools") || !strcmp(action,"useSpool") || !strcmp(action,"assign") || !strcmp(action,"vendors") || !strcmp(action,"materials") || !strcmp(action,"colors") || !strcmp(action,"lookup")))) {server.send(403,"text/plain","Integration disabled");return;}
    if(!strcmp(action,"sendTag") && (!lastTagRevision || (d["tagRevision"]|0U)!=lastTagRevision)) {server.send(409,"text/plain","Tag changed");return;}
    delete integrationJob; integrationJob=new(std::nothrow) IntegrationJob;
    if(!integrationJob){server.send(503,"text/plain","Insufficient memory");return;}
    IntegrationJob& j=*integrationJob; j.config=integrationConfig; strlcpy(j.action,action,sizeof(j.action));
    const char* vendor=d["vendor"]|"";const char* material=d["material"]|"";
    if(strlen(vendor)>=sizeof(j.vendor)||strlen(material)>=sizeof(j.material)){delete integrationJob;integrationJob=nullptr;server.send(400,"text/plain","Invalid filter");return;}
    strlcpy(j.vendor,vendor,sizeof(j.vendor));strlcpy(j.material,material,sizeof(j.material));
    strlcpy(j.targetFormat,d["format"]|"standard",sizeof(j.targetFormat));
    if(!strcmp(action,"useSpool") && strcmp(j.targetFormat,"qidi") && strcmp(j.targetFormat,"basic") && strcmp(j.targetFormat,"standard") && strcmp(j.targetFormat,"extended")) {delete integrationJob;integrationJob=nullptr;server.send(400,"text/plain","Invalid format");return;}
    j.offset=d["offset"]|0; j.spoolId=d["spoolId"]|0; j.head=d["head"]|255; j.confirmation=d["confirmation"]|0;
    if(j.offset%6 || j.offset>unsigned(UINT16_MAX)*6){delete integrationJob;integrationJob=nullptr;server.send(400,"text/plain","Invalid offset");return;}
    if(!strcmp(action,"sendTag")) {
      integrationCaptureTag(j);
    }
    integrationBusy.store(true,std::memory_order_release);
    if(xTaskCreatePinnedToCore(integrationWorker,"integration",8192,nullptr,1,nullptr,0)!=pdPASS){integrationBusy.store(false);delete integrationJob;integrationJob=nullptr;server.send(503,"text/plain","Worker unavailable");return;}
    if (++integrationJobSequence == 0) ++integrationJobSequence;
    server.send(202,"application/json",String("{\"ok\":true,\"id\":")+integrationJobSequence+"}");
  });
  server.on("/api/integration/job",HTTP_GET,[]{
    if(server.hasArg("id") && strtoul(server.arg("id").c_str(),nullptr,10)!=integrationJobSequence){server.send(409,"text/plain","Job replaced");return;}
    JsonDocument d; bool busy=integrationBusy.load(std::memory_order_acquire);d["busy"]=busy;
    if(!busy && integrationJob){IntegrationJob& j=*integrationJob;d["action"]=j.action;d["code"]=j.code;d["confirmation"]=j.confirmation;d["printState"]=j.state.printState;d["more"]=j.more;
      JsonArray a=d["spools"].to<JsonArray>();JsonArray opts=d["options"].to<JsonArray>();for(unsigned i=0;i<j.count;i++){auto& s=j.spools[i];if(!strcmp(j.action,"vendors"))opts.add(s.vendor);else if(!strcmp(j.action,"materials"))opts.add(s.material);else{auto o=a.add<JsonObject>();o["id"]=s.id;o["vendor"]=s.vendor;o["material"]=s.material;o["name"]=s.name;o["variant"]=s.variant;o["color"]=s.color;if(s.remaining>=0)o["remaining"]=s.remaining;uint32_t rgb;if(integrationRgb(s.color,rgb))o["colorName"]=String(integrationColorName(rgb));}}
      JsonArray h=d["heads"].to<JsonArray>();for(auto& x:j.state.heads){auto o=h.add<JsonObject>();o["loaded"]=x.loaded;o["spoolId"]=x.spoolId;o["vendor"]=x.vendor;o["material"]=x.material;o["variant"]=x.variant;o["color"]=x.color;uint32_t rgb;if(integrationRgb(x.color,rgb))o["colorName"]=String(integrationColorName(rgb));}}
    String body;serializeJson(d,body);server.send(200,"application/json",body);
  });
  server.on("/api/integration/tag",HTTP_GET,[]{
    if(!integrationConfig.u1Enabled){server.send(403,"text/plain","U1 disabled");return;}
    if(tagLookupPhase!=TagLookupPhase::Idle){server.send(409,"text/plain","Busy");return;}
    JsonDocument d; d["revision"]=lastTagRevision;d["uid"]=lastReadUid;
    const auto& tag=hasSpoolmanDisplay?*spoolmanDisplayRecord:lastReadRecord;
    d["vendor"]=tag.brand;d["material"]=tag.material;d["variant"]=tag.subtype;
    if(hasSpoolmanDisplay && tag.colorHex[0])d["color"]=tag.colorHex;
    else if(lastReadRecord.format==boxrfid::TagFormat::QidiMifareClassic){char hex[8];snprintf(hex,sizeof(hex),"#%06lX",static_cast<unsigned long>(ui::qidiColorById(lastReadRecord.qidiColorId).rgb));d["color"]=hex;}
    else d["color"]=tag.colorHex;
    if(hasSpoolmanDisplay && spoolmanRemainingWeight>=0)d["remainingWeight"]=spoolmanRemainingWeight;
    String body;serializeJson(d,body);server.send(200,"application/json",body);
  });
  server.on("/api/log", HTTP_GET, [] {
    JsonDocument doc;
    std::unique_ptr<char[]> snapshot(new(std::nothrow) char[WebLog::capacity + 1]);
    if (!snapshot) { server.send(503); return; }
    appLog.snapshot(snapshot.get());
    doc["enabled"] = appLog.enabled.load();
    doc["text"] = static_cast<const char*>(snapshot.get());
    String response; serializeJson(doc, response);
    server.sendHeader("Cache-Control", "no-store");
    server.send(200, "application/json", response);
  });
  server.on("/api/log", HTTP_POST, [] {
    if (server.arg("action") == "clear") appLog.clear();
    else if (server.arg("action") == "enable") {
      if (!appLog.start()) { server.send(503); return; }
      Serial.printf("Reset reason=%d; heap=%u, largest=%u\n",int(esp_reset_reason()),
                    unsigned(ESP.getFreeHeap()),unsigned(heap_caps_get_largest_free_block(MALLOC_CAP_8BIT)));
    }
    else if (server.arg("action") == "disable") {
      appLog.enabled = false;
      ets_install_putc2(nullptr);
    }
    else { server.send(400, "text/plain", "Invalid action"); return; }
    server.send(200, "application/json", "{\"ok\":true}");
  });
  server.on("/api/write-defaults-diagnostic", HTTP_GET, [] {
    JsonDocument result;
    JsonObject last = result["lastSave"].to<JsonObject>();
    last["key"] = lastDefaultsKey;
    last["opened"] = lastDefaultsOpened;
    last["written"] = lastDefaultsWritten;
    last["expected"] = lastDefaultsExpected;
    JsonObject saved = result["stored"].to<JsonObject>();
    const char* keys[] = {"writeQidi", "writeOs1", "writeOs2", "writeOs3"};
    result["storage"] = "SPIFFS";
    {
      for (const char* key : keys) {
        char path[32]; snprintf(path, sizeof(path), "/%s.json", key);
        File file = SPIFFS.open(path, FILE_READ);
        String value = file ? file.readString() : String();
        if (file) file.close();
        JsonDocument entry;
        if (value.length() && !deserializeJson(entry, value)) saved[key].set(entry.as<JsonVariantConst>());
        else saved[key] = nullptr;
      }
    }
    String body; serializeJson(result, body);
    server.send(200, "application/json", body);
  });
  server.on("/api/settings",HTTP_GET,[]{
    JsonDocument d;
    d["autoRead"]=autoReadEnabled; d["tagDetails"]=tagDetailsEnabled; d["rawDetails"]=rawDetailsEnabled;
    d["language"]=static_cast<uint8_t>(boxrfid::i18n::currentLanguage());
    d["dimEnabled"]=dimEnabled; d["dimTimeout"]=dimEnabled ? dimTimeoutChoice : 7;
    d["dimDuration"]=dimTimeoutChoice; d["dimPercent"]=dimPercent;
    d["brightness"]=displayBrightness; d["contrast"]=displayContrast;
    d["hideTagEnabled"]=autoHideTagEnabled; d["hideTagSeconds"]=autoHideTagEnabled ? tagHideSeconds : 0;
    d["hideTagDuration"]=tagHideSeconds;
    d["openSpoolFields"]=openSpoolFieldMask; d["diameter"]=openSpoolDiameter;
    JsonObject labels=d["labels"].to<JsonObject>();
    for(uint16_t i=1;i<=boxrfid::i18n::keyCount();++i){Key key=static_cast<Key>(i);const char* name=boxrfid::i18n::webLabelName(key);if(name)labels[name]=tr(key);}
    String json; serializeJson(d,json); server.send(200,"application/json",json);
  });
  server.on("/api/settings",HTTP_POST,[]{
    JsonDocument d;
    if(deserializeJson(d,server.arg("plain"))){server.send(400,"application/json","{\"error\":\"Invalid settings\"}");return;}
    if(d["autoRead"].is<bool>())autoReadEnabled=d["autoRead"].as<bool>();
    if(d["tagDetails"].is<bool>())tagDetailsEnabled=d["tagDetails"].as<bool>();
    if(d["rawDetails"].is<bool>())rawDetailsEnabled=d["rawDetails"].as<bool>();
    if(d["language"].is<uint8_t>() && d["language"].as<uint8_t>()<=2)boxrfid::i18n::setLanguage(static_cast<Language>(d["language"].as<uint8_t>()));
    if(d["dimEnabled"].is<bool>())dimEnabled=d["dimEnabled"].as<bool>();
    if(d["dimTimeout"].is<uint8_t>()){
      const uint8_t v=d["dimTimeout"].as<uint8_t>();
      if(v<=6)dimTimeoutChoice=v; else if(v==7)dimEnabled=false;
    }
    if(d["dimPercent"].is<uint8_t>()){uint8_t v=d["dimPercent"].as<uint8_t>();const uint8_t allowed[]={5,10,15,20,25,30,40,50,60,70,80,90};for(uint8_t x:allowed)if(x==v)dimPercent=v;}
    if(d["hideTagEnabled"].is<bool>())autoHideTagEnabled=d["hideTagEnabled"].as<bool>();
    if(d["hideTagSeconds"].is<uint8_t>()){
      const uint8_t v=d["hideTagSeconds"].as<uint8_t>();
      if(v==0)autoHideTagEnabled=false; else if(v>=2&&v<=30)tagHideSeconds=v;
    }
    if(d["brightness"].is<uint8_t>())displayBrightness=constrain(d["brightness"].as<uint8_t>(),10,100);
    if(d["contrast"].is<uint8_t>())displayContrast=constrain(d["contrast"].as<uint8_t>(),10,100);
    if(d["openSpoolFields"].is<uint8_t>())openSpoolFieldMask=d["openSpoolFields"].as<uint8_t>()&0x3f;
    if(d["diameter"].is<const char*>()){const char* v=d["diameter"].as<const char*>();strlcpy(openSpoolDiameter,strcmp(v,"2.85")==0?"2.85":"1.75",sizeof(openSpoolDiameter));}
    if(!tagDetailsEnabled)rawDetailsEnabled=false;
    preferences.begin("boxrfid",false);
    preferences.putBool("autoRead",autoReadEnabled); preferences.putBool("tagDetails",tagDetailsEnabled); preferences.putBool("rawDetails",rawDetailsEnabled);
    preferences.putBool("dimEnabled",dimEnabled); preferences.putUChar("language",static_cast<uint8_t>(boxrfid::i18n::currentLanguage()));
    preferences.putUChar("dimTimeout",dimTimeoutChoice); preferences.putUChar("dimPercent",dimPercent);
    preferences.putBool("hideTagEnabled",autoHideTagEnabled); preferences.putUChar("hideTagSeconds",tagHideSeconds);
    preferences.putUChar("brightness",displayBrightness); preferences.putUChar("contrast",displayContrast);
    preferences.putUChar("osFields",openSpoolFieldMask); preferences.putString("osDiameter",openSpoolDiameter); preferences.end();
    displayDimmed=false; lastInteractionAt=millis(); ledcWrite(BACKLIGHT_CHANNEL,displayBrightness*255/100);
    showScreen(currentScreen); server.send(200,"application/json","{\"ok\":true}");
  });
  server.on("/api/catalog",HTTP_GET,[]{if(strcmp(server.arg("format").c_str(),"openspool"))return sendErrorJson(400,Key::CatalogUnsupported);sendCatalog(server.arg("kind").c_str());});
  server.on("/api/catalog",HTTP_POST,updateCatalog);
  server.on("/api/qidi/catalog",HTTP_GET,[]{sendQidiCatalogSummary();});
  server.on("/api/qidi/reset",HTTP_POST,[]{
    if (qidiBusy()) return cfgError(409);
    if (!boxrfid::qidiCfgReset()) return cfgError(507);
    catalogChanged();
    sendQidiCatalogSummary();
  });
  server.on("/api/qidi/upload",HTTP_POST,[]{
    int error=qidiUploadError;
    if (!error) error=qidiUploadComplete && qidiUploadBuffer?importCatalog(qidiUploadBuffer,qidiUploadLength):400;
    free(qidiUploadBuffer);
    qidiUploadBuffer=nullptr;
    qidiUploadComplete=false;
    qidiUploadError=0;
    if (error) return cfgError(error);
    sendQidiCatalogSummary();
  },receiveCfg);
  server.on("/api/qidi/printer/test",HTTP_POST,[]{requestPrinter(false);});
  server.on("/api/qidi/printer/download",HTTP_POST,[]{requestPrinter(true);});
  server.on("/api/qidi/printer/status",HTTP_GET,[]{
    server.sendHeader("Cache-Control","no-store");
    if (server.arg("job")!=String(qidiJobId) || qidiJobState==Job::Idle) return sendErrorJson(409,Key::QidiTestFirst);
    if (qidiBusy()) return server.send(202,"application/json",String("{\"job\":")+qidiJobId+"}");
    if (qidiJobError) return cfgError(qidiJobError,qidiJobError==502?qidiJobHttpCode:0);
    sendQidiCatalogSummary();
  });
  server.on("/api/sd",HTTP_GET,[]{
    if (qidiBusy()) return cfgError(409);
    JsonDocument d;
    server.sendHeader("Cache-Control","no-store");
    if (!boxrfid::sdContents(server.hasArg("path")?server.arg("path"):String("/"),server.arg("offset").toInt(),d))
      return sendErrorJson(400,Key::SdFailure);
    String body;
    serializeJson(d,body);
    server.send(200,"application/json",body);
  });
  server.on("/api/sd/format",HTTP_POST,[]{
    if (qidiBusy()) return cfgError(409);
    bool hadCatalog=boxrfid::qidiCfgUsingCustom() && !strcmp(boxrfid::qidiCfgStorageName(),"SD");
    bool ok=boxrfid::sdFormat(server.header("X-SD-Confirm"));
    if (hadCatalog && strcmp(boxrfid::qidiCfgStorageName(),"SD")) catalogChanged();
    if (!ok) return sendErrorJson(409,Key::SdFailure);
    server.send(200,"application/json","{\"ok\":true}");
  });
  server.on("/api/screenshot.bmp",HTTP_GET,[]{
    if(!screenCapture.begin()){server.send(503,"application/json","{\"error\":\"Nicht genug Arbeitsspeicher für Bildschirmfoto\"}");return;}
    captureNextRow=0;captureScreen=true;
    lv_obj_invalidate(lv_screen_active());
    lv_refr_now(display);
    captureScreen=false;
    if(!screenCapture.complete()) {screenCapture.clear();server.send(503,"application/json","{\"error\":\"Displaybild konnte nicht vollständig erfasst werden\"}");return;}
    uint8_t header[boxrfid::ScreenCapture::kBmpHeaderBytes];
    static uint8_t row[boxrfid::ScreenCapture::kBmpRowBytes];
    screenCapture.bmpHeader(header);
    server.sendHeader("Cache-Control","no-store");
    server.setContentLength(sizeof(header)+boxrfid::ScreenCapture::kBmpRowBytes*boxrfid::ScreenCapture::kHeight);
    server.send(200,"image/bmp","");
    server.sendContent(reinterpret_cast<const char*>(header),sizeof(header));
    for(uint16_t y=0;y<boxrfid::ScreenCapture::kHeight;y++) {
      if(!screenCapture.bmpRow(y,row)) break;
      server.sendContent(reinterpret_cast<const char*>(row),sizeof(row));
    }
    screenCapture.clear();
  });
  server.on("/api/scan",HTTP_GET,[]{
    if(tagLookupPhase!=TagLookupPhase::Idle || tagLookupBusy.load()){server.send(409,"text/plain","Busy");return;}
    if(!nfcReady){server.send(503,"application/json","{\"error\":\"PN532 nicht bereit\"}");return;}
    const uint32_t previous=lastTagRevision, started=millis();
    while(millis()-started<5000 && lastTagRevision==previous){
      if(scanAndDisplayTag(40)) break;
      lv_timer_handler();delay(5);
    }
    if(lastTagRevision==previous){server.send(404,"application/json","{\"error\":\"Tag nicht erkannt oder nicht lesbar\"}");return;}
    JsonDocument d; d["uid"]=lastReadUid;
    const auto& tag=lastReadRecord;
    d["type"]=tag.format==boxrfid::TagFormat::QidiMifareClassic?"QIDI Tag":
      tag.openSpoolTier==boxrfid::OpenSpoolTier::Extended?"OpenSpool Extended":
      tag.openSpoolTier==boxrfid::OpenSpoolTier::Standard?"OpenSpool Standard":"OpenSpool Basic";
    if(tag.brand[0])d["brand"]=tag.brand;
    if(tag.material[0])d["material"]=tag.material;
    if(tag.subtype[0])d["subtype"]=tag.subtype;
    if(tag.format==boxrfid::TagFormat::QidiMifareClassic){
      const auto color=ui::qidiColorById(tag.qidiColorId);char hex[8];
      snprintf(hex,sizeof(hex),"#%06lX",static_cast<unsigned long>(color.rgb));
      d["colorHex"]=hex;d["colorName"]=color.name;
    }else if(tag.colorHex[0]){
      d["colorHex"]=tag.colorHex;uint32_t rgb=strtoul(tag.colorHex+(tag.colorHex[0]=='#'),nullptr,16);
      if(strlen(tag.colorHex)==9)rgb>>=8;d["colorName"]=ui::nearestColorName(rgb);
    }
    String response;serializeJson(d,response);server.send(200,"application/json",response);
  });
  server.on("/update", HTTP_POST, [] {
    if (otaFailed) {
      String response = String("Firmwareupdate fehlgeschlagen: ") + otaFailureReason;
      server.send(500, "text/plain; charset=utf-8", response);
      ui::otaClose();
      otaInProgress = false;
      if (pointer) lv_indev_enable(pointer, true);
      return;
    }
    server.sendHeader("Connection", "close");
    server.send(200, "text/plain; charset=utf-8", "Firmware installiert. Neustart...");
    delay(1200);
    ESP.restart();
  }, [] {
    HTTPRaw& upload = server.raw();
    if (upload.status == RAW_START) {
      otaFailed = false;
      otaInProgress = true;
      // Firmware progress needs a readable screen and owns the idle timer.
      // Resume the normal countdown from a fresh interval after an abort.
      displayDimmed = false;
      lastInteractionAt = millis();
      ledcWrite(BACKLIGHT_CHANNEL, displayBrightness * 255 / 100);
      otaReceivedBytes = 0;
      otaTotalBytes = static_cast<size_t>(server.clientContentLength());
      otaFailureReason = "Unbekannter Fehler";
      otaLastUiService = millis();
      if (pointer) lv_indev_enable(pointer, false);
      ui::otaStart();
      lv_refr_now(display);
      const size_t firmwareSize = otaTotalBytes;
      if (!firmwareSize) {
        otaFailed = true;
        otaFailureReason = "Die Firmwaredatei ist leer";
      } else if (!Update.begin(firmwareSize, U_FLASH)) {
        otaFailed = true;
        otaFailureReason = Update.errorString();
      }
    } else if (upload.status == RAW_WRITE) {
      if (!otaFailed && Update.write(upload.buf, upload.currentSize) != upload.currentSize) {
        otaFailed = true;
        otaFailureReason = Update.errorString();
      }
      otaReceivedBytes += upload.currentSize;
      serviceOtaUpload();
    } else if (upload.status == RAW_END) {
      if (!otaFailed && !Update.end(true)) {
        otaFailed = true;
        otaFailureReason = Update.errorString();
      } else if (otaFailed && Update.isRunning()) {
        Update.abort();
      }
      if (!otaFailed) { ui::otaSetProgress(100); lv_refr_now(display); }
      otaInProgress = false;
      lastInteractionAt = millis();
      if (pointer) lv_indev_enable(pointer, true);
    } else if (upload.status == RAW_ABORTED) {
      if (Update.isRunning()) Update.abort();
      otaFailed = true;
      otaFailureReason = "Upload abgebrochen";
      otaInProgress = false;
      lastInteractionAt = millis();
      ui::otaClose();
      if (pointer) lv_indev_enable(pointer, true);
    }
  });
  server.onNotFound([]{ if(hotspotActive){server.sendHeader("Location","http://192.168.4.1/wifi",true);server.send(302,"text/plain","Set up Wi-Fi");} else server.send(404,"text/plain","Not found"); });
  server.begin(); webStarted=true;
}
void setup() {
  Serial.begin(115200); delay(300); Serial.println("BoxRFID Touch LVGL boot");
  tft.begin(); tft.setRotation(1); tft.fillScreen(TFT_BLACK);
  ledcSetup(BACKLIGHT_CHANNEL, 5000, 8); ledcAttachPin(BACKLIGHT_PIN, BACKLIGHT_CHANNEL); ledcWrite(BACKLIGHT_CHANNEL, 255);
  Wire.begin(PN532_SDA, PN532_SCL);
  nfc.begin();
  nfcReady = nfc.getFirmwareVersion() != 0;
  if(nfcReady) nfc.SAMConfig();
  Serial.printf("PN532 detected: %s\n", nfcReady ? "yes" : "no");
  pinMode(TOUCH_CS, OUTPUT); digitalWrite(TOUCH_CS, HIGH);
  const bool qidiCfgLoaded=boxrfid::qidiCfgBegin();
  if (!SPIFFS.exists("/integration.json") && SPIFFS.exists("/integration.bak")) SPIFFS.rename("/integration.bak","/integration.json");
  { File f=SPIFFS.open("/integration.json",FILE_READ); JsonDocument d;
    if(f && !deserializeJson(d,f)){integrationConfig.spoolmanUrl=d["spoolmanUrl"]|"";integrationConfig.u1Host=d["u1Host"]|"";integrationConfig.u1Port=d["u1Port"]|7125;integrationConfig.u1Enabled=d["u1Enabled"]|true;integrationConfig.spoolmanEnabled=d["spoolmanEnabled"]|true;} if(f)f.close(); }
  restoreTouchAfterSd();
  touch.begin(touchscreenSPI);
  touch.setRotation(1);
  boxrfid::qidiCfgSetTouchBusCallbacks(pauseTouchForSd,restoreTouchAfterSd);
  Serial.printf("QIDI CFG storage: %s; custom catalog %s\n",boxrfid::qidiCfgStorageName(),qidiCfgLoaded?"loaded":"factory defaults");
  lv_init();
  lv_tick_set_cb(lvglTick);
  display=lv_display_create(320,240);
  lv_display_set_flush_cb(display,drawBuffer);
  pixels = static_cast<uint16_t*>(heap_caps_malloc(320 * 24 * sizeof(uint16_t), MALLOC_CAP_8BIT));
  if (!pixels) { Serial.println("Cannot allocate LVGL draw buffer; stopping."); while (true) delay(1000); }
  lv_display_set_buffers(display,pixels,nullptr,320 * 24 * sizeof(uint16_t),LV_DISPLAY_RENDER_MODE_PARTIAL);
  pointer=lv_indev_create();
  lv_indev_set_type(pointer,LV_INDEV_TYPE_POINTER);lv_indev_set_read_cb(pointer,touchRead);
  Serial.println("LVGL ready; connecting to saved WiFi");
  preferences.begin("boxrfid",true);
  autoReadEnabled=preferences.getBool("autoRead",true);
  tagDetailsEnabled=preferences.getBool("tagDetails",true);
  rawDetailsEnabled=preferences.getBool("rawDetails",false);
  dimEnabled=preferences.getBool("dimEnabled",true);
  dimTimeoutChoice=preferences.getUChar("dimTimeout",2); if(dimTimeoutChoice>6){dimTimeoutChoice=2;dimEnabled=false;}
  dimPercent=preferences.getUChar("dimPercent",10);
  autoHideTagEnabled=preferences.getBool("hideTagEnabled",true);
  tagHideSeconds=preferences.getUChar("hideTagSeconds",5); if(tagHideSeconds<2||tagHideSeconds>30)tagHideSeconds=5;
  displayBrightness=constrain(preferences.getUChar("brightness",100),10,100); displayContrast=constrain(preferences.getUChar("contrast",50),10,100); ledcWrite(BACKLIGHT_CHANNEL,displayBrightness*255/100);
  openSpoolFieldMask=preferences.getUChar("osFields",0x07); String osDiameterValue=preferences.getString("osDiameter","1.75"); strlcpy(openSpoolDiameter,osDiameterValue=="2.85"?"2.85":"1.75",sizeof(openSpoolDiameter));
  const uint8_t language=preferences.getUChar("language",1);
  boxrfid::i18n::setLanguage(language <= 2 ? static_cast<Language>(language) : Language::English);
  configuredSsid=preferences.getString("ssid","");configuredBssid=preferences.getString("bssid","");
  String password=preferences.getString("password","");
  preferences.end();
  showScreen(Screen::Home);
  lv_refr_now(display);
  Serial.printf("Settings loaded: autoRead=%u tagDetails=%u rawDetails=%u\n", autoReadEnabled, tagDetailsEnabled, rawDetailsEnabled);
  WiFi.persistent(false);
  WiFi.mode(configuredSsid.isEmpty() ? WIFI_AP : WIFI_STA);
  WiFi.setSleep(false);
  wifiAttemptAt=millis();
  if (configuredSsid.isEmpty()) startHotspot();
  else {
    WiFi.setAutoReconnect(true);
    if(configuredBssid.length()==17){uint8_t b[6];if(sscanf(configuredBssid.c_str(),"%hhx:%hhx:%hhx:%hhx:%hhx:%hhx",&b[0],&b[1],&b[2],&b[3],&b[4],&b[5])==6)WiFi.begin(configuredSsid.c_str(),password.c_str(),0,b);else WiFi.begin(configuredSsid.c_str(),password.c_str());}else WiFi.begin(configuredSsid.c_str(),password.c_str());
  }
  routes();
  lastInteractionAt=millis();
}
void loop() {
  lv_timer_handler();
  if (!integrationBusy.load(std::memory_order_acquire) && integrationJob && integrationUi &&
      integrationJob->displayRequest && !integrationJob->applied && strcmp(integrationJob->action,"useSpool")) {
    auto& j=*integrationJob;j.applied=true;
    const bool spoolIdNotFound=!strcmp(j.action,"lookup") && j.code==404 && integrationUi->spoolIdLookupPending;
    Serial.printf("Integration %s result=%d stack-watermark=%u heap=%u largest=%u\n",j.action,j.code,unsigned(j.stackRemaining),unsigned(j.freeHeap),unsigned(j.maxHeapBlock));
    if(j.code==integration::Ok) {
      integrationUi->confirmation=0;integrationUi->confirmHead=255;
      strlcpy(integrationUi->status,tr(!strcmp(j.action,"sendTag") ? Key::IntegrationSent : Key::IntegrationSuccess),sizeof(integrationUi->status));
      if(!strcmp(j.action,"state")) {
        for(unsigned i=0;i<4;i++){const auto& h=j.state.heads[i];
          strlcpy(integrationUi->headVendor[i],strcasecmp(h.vendor,"NONE")?h.vendor:"",sizeof(integrationUi->headVendor[i]));
          strlcpy(integrationUi->headMaterial[i],strcasecmp(h.material,"NONE")?h.material:"",sizeof(integrationUi->headMaterial[i]));
          uint32_t rgb=0;integrationUi->headColorValid[i]=integrationRgb(h.color,rgb);if(integrationUi->headColorValid[i]){integrationUi->headColors[i]=rgb;strlcpy(integrationUi->headColorNames[i],integrationColorName(rgb),sizeof(integrationUi->headColorNames[i]));}else{integrationUi->headColors[i]=0;integrationUi->headColorNames[i][0]=0;}}
      } else if(!strcmp(j.action,"vendors") || !strcmp(j.action,"materials") || !strcmp(j.action,"colors")) {
        integrationUi->status[0]=0;integrationUi->browseCount=j.count;integrationUi->browseHasNext=j.more;
        for(unsigned i=0;i<j.count;i++){const auto& s=j.spools[i];integrationUi->browseSpools[i]=s;uint32_t rgb=0;
          if(!strcmp(j.action,"vendors"))strlcpy(integrationUi->browseLabels[i],s.vendor,sizeof(integrationUi->browseLabels[i]));
          else if(!strcmp(j.action,"materials"))strlcpy(integrationUi->browseLabels[i],s.material,sizeof(integrationUi->browseLabels[i]));
          else {const bool valid=integrationRgb(s.color,rgb);integrationUi->browseColors[i]=rgb;const char* name=valid?integrationColorName(rgb):"";
            if(s.remaining>=0)snprintf(integrationUi->browseLabels[i],sizeof(integrationUi->browseLabels[i]),"#%d %s %.0f g",s.id,name,s.remaining);
            else snprintf(integrationUi->browseLabels[i],sizeof(integrationUi->browseLabels[i]),"#%d %s",s.id,name);}}
      } else if(!strcmp(j.action,"lookup") && j.count) {
        const auto& s=j.spools[0];integrationUi->selected=s.id;integrationUi->confirmation=0;integrationUi->status[0]=0;
        integrationUi->spoolmanHasTags=s.hasTags;strlcpy(integrationUi->spoolmanTagUids,s.tagUids,sizeof(integrationUi->spoolmanTagUids));
        uint32_t rgb=0;integrationUi->selectedColorValid=integrationRgb(s.color,rgb);integrationUi->selectedColor=rgb;const char* color=integrationUi->selectedColorValid?integrationColorName(rgb):"";
        snprintf(integrationUi->selectedLabel,sizeof(integrationUi->selectedLabel),"#%d  %s\n%s  %s",s.id,s.vendor,s.material,color);
        if(s.remaining>=0)snprintf(integrationUi->selectedWeight,sizeof(integrationUi->selectedWeight),"%.0f g",s.remaining);else integrationUi->selectedWeight[0]=0;
        if(integrationUi->spoolIdLookupPending){integrationUi->spoolIdLookupPending=false;if(currentScreen==Screen::U1LookupId)showScreen(integrationUi->spoolmanIdLookupFlow?Screen::SpoolmanDetail:Screen::U1SpoolDetail);}
        else if(integrationUi->spoolmanUpdatedPending){integrationUi->spoolmanUpdatedPending=false;strlcpy(integrationUi->status,tr(Key::SpoolmanUpdated),sizeof(integrationUi->status));showScreen(Screen::SpoolmanDetail);}
      } else if(!strcmp(j.action,"moveUid")) {
        integrationUi->spoolmanAssignmentFlow=false;
        if(j.code==integration::Ok){integrationUi->spoolmanUpdatedPending=true;lastTagRevision=0;lastReadUid[0]=0;lastRawJson[0]=0;lastReadRecord=boxrfid::TagRecord{};tagLookupForU1=false;
          strlcpy(integrationUi->status,tr(Key::SpoolmanUpdated),sizeof(integrationUi->status));startIntegrationDisplay("lookup");}
        else strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));
      } else if(!strcmp(j.action,"clearTags")) {
        integrationUi->spoolmanHasTags=false;integrationUi->spoolmanTagUids[0]=0;strlcpy(integrationUi->status,tr(Key::IntegrationSuccess),sizeof(integrationUi->status));
        startIntegrationDisplay("lookup");
      } else if(!strcmp(j.action,"linkUid") && j.count) {
        const auto& s=j.spools[0];
        delete spoolmanDisplayRecord;spoolmanDisplayRecord=new(std::nothrow) boxrfid::TagRecord(lastReadRecord);
        if(!spoolmanDisplayRecord) {
          j.code=integration::Transport;
          strlcpy(integrationUi->status,tr(Key::IntegrationFailed),sizeof(integrationUi->status));
        } else {
          if(s.vendor[0])strlcpy(spoolmanDisplayRecord->brand,s.vendor,sizeof(spoolmanDisplayRecord->brand));
          if(s.material[0])strlcpy(spoolmanDisplayRecord->material,s.material,sizeof(spoolmanDisplayRecord->material));
          if(s.variant[0])strlcpy(spoolmanDisplayRecord->subtype,s.variant,sizeof(spoolmanDisplayRecord->subtype));
          uint32_t rgb=0;if(integrationRgb(s.color,rgb))snprintf(spoolmanDisplayRecord->colorHex,sizeof(spoolmanDisplayRecord->colorHex),"#%s",s.color+(s.color[0]=='#'));
          spoolmanRemainingWeight=s.remaining;spoolmanMatchedId=s.id;hasSpoolmanDisplay=true;
          integrationUi->u1AssigningTag=false;integrationUi->tagRevision=lastTagRevision;
          snprintf(integrationUi->status,sizeof(integrationUi->status),"Spoolman #%d",s.id);
        }
      }
    } else if(j.code==integration::ConfirmRequired) {
      integrationUi->confirmation=j.confirmation;integrationUi->confirmHead=j.head;
      strlcpy(integrationUi->confirmAction,j.action,sizeof(integrationUi->confirmAction));
      strlcpy(integrationUi->status,tr(Key::IntegrationRepeat),sizeof(integrationUi->status));
    } else {integrationUi->confirmation=0;if(!strcmp(j.action,"lookup"))integrationUi->selected=0;snprintf(integrationUi->status,sizeof(integrationUi->status),"%s (%d)",tr(Key::IntegrationFailed),j.code);}
    const bool assigned=!strcmp(j.action,"assign") && j.code==integration::Ok && (currentScreen==Screen::U1SpoolDetail || (currentScreen==Screen::U1 && integrationUi->spoolmanAssignToU1));
    const bool sent=!strcmp(j.action,"sendTag") && currentScreen==Screen::IntegrationTagConfirm;
    const bool linked=!strcmp(j.action,"linkUid") && j.code==integration::Ok && currentScreen==Screen::U1SpoolDetail;
    if(assigned){integrationUi->spoolmanAssignToU1=false;startIntegrationDisplay("state");showScreen(Screen::U1);}
    else if(linked && integrationUi->spoolmanAssignmentFlow){integrationUi->spoolmanAssignmentFlow=false;lastTagRevision=0;lastReadUid[0]=0;lastRawJson[0]=0;lastReadRecord=boxrfid::TagRecord{};delete spoolmanDisplayRecord;spoolmanDisplayRecord=nullptr;hasSpoolmanDisplay=false;spoolmanRemainingWeight=-1;spoolmanMatchedId=0;screenEvent(Screen::Spoolman,0);}
    else if(linked){showScreen(Screen::IntegrationTagConfirm);}
    else if(sent && j.code==integration::Ok){showScreen(Screen::U1);}
    else if(sent){showScreen(Screen::IntegrationTagConfirm);ui::showWriteValidationError(integrationUi->status);}
    else if(currentScreen==Screen::Spoolman || currentScreen==Screen::SpoolmanDetail || currentScreen==Screen::SpoolmanInfo || currentScreen==Screen::SpoolmanConfirmDeleteTags || currentScreen==Screen::SpoolmanLinkConfirm || currentScreen==Screen::U1 || currentScreen==Screen::U1Browse || currentScreen==Screen::U1SpoolDetail)showScreen(currentScreen);
    if(spoolIdNotFound){integrationUi->spoolIdLookupPending=false;integrationUi->status[0]=0;if(currentScreen==Screen::U1LookupId)ui::showSpoolIdNotFound();}
  }
  if (!integrationBusy.load(std::memory_order_acquire) && integrationJob &&
      !integrationJob->applied && !strcmp(integrationJob->action,"useSpool")) {
    integrationJob->applied = true;
    if (integrationJob->code == integration::Ok && integrationJob->count) {
      const auto& spool=integrationJob->spools[0];
      if(currentScreen!=Screen::Home && currentScreen!=Screen::Spoolman && currentScreen!=Screen::U1) integrationJob->code=-10;
      else {
        const char* f=integrationJob->targetFormat;
        const auto format=!strcmp(f,"qidi")?boxrfid::TagFormat::QidiMifareClassic:boxrfid::TagFormat::OpenSpoolNtag;
        const auto tier=!strcmp(f,"basic")?boxrfid::OpenSpoolTier::Basic:!strcmp(f,"extended")?boxrfid::OpenSpoolTier::Extended:!strcmp(f,"qidi")?boxrfid::OpenSpoolTier::Unknown:boxrfid::OpenSpoolTier::Standard;
        boxrfid::TagRecord draft;integration::QidiIndices ids;
        if(integration::spoolToTag(spool,format,tier,draft,ids)!=integration::Ok) integrationJob->code=-11;
        else {writeFormat=format;writeTier=tier;writeDraft=draft;writePageIndex=0;openSelection={};qidiSelection={};
          if(format==boxrfid::TagFormat::QidiMifareClassic){qidiSelection.manufacturer=ids.manufacturer;qidiSelection.material=ids.material;qidiSelection.color=ids.color;}
          prepareWriteDraft();showScreen(Screen::Write);}
      }
    }
    if(integrationJob->displayRequest && integrationJob->code!=integration::Ok && integrationUi){snprintf(integrationUi->status,sizeof(integrationUi->status),"%s (%d)",tr(Key::IntegrationFailed),integrationJob->code);showScreen(currentScreen);}
  }
  if(!otaInProgress)serviceTagLookup();
  static uint32_t lastLogFlush = 0;
  if (!otaInProgress && appLog.flushDue(millis() - lastLogFlush >= 5000)) {
    lastLogFlush = millis();
    std::unique_ptr<char[]> pending(new(std::nothrow) char[WebLog::capacity + 1]);
    if (pending) {
      size_t count = appLog.snapshot(pending.get(), true);
      boxrfid::sdAppendLog(pending.get(), count);
    }
  }
  if (!otaInProgress && autoHideTagEnabled && tagHideSeconds && tagPopupVisible && millis() - tagPopupOpenedAt >= uint32_t(tagHideSeconds) * 1000 &&
      currentScreen == Screen::Home) {
    ui::closeResult();
    tagPopupVisible = false;
  }
  if (!otaInProgress && tagLookupPhase==TagLookupPhase::Idle && !tagLookupBusy.load() && u1WaitingForTag && nfcReady) {
    scanAndDisplayTag(35);
  } else if (!otaInProgress && tagLookupPhase==TagLookupPhase::Idle && !tagLookupBusy.load() && scanRequested && nfcReady) {
    if (scanAndDisplayTag(35)) scanRequested = false;
  } else if (!otaInProgress && tagLookupPhase==TagLookupPhase::Idle && !tagLookupBusy.load() && !hotspotPopupShown && autoReadEnabled && nfcReady && currentScreen == Screen::Home && !tagPopupVisible) {
    if (awaitingTagRemoval) {
      uint8_t ignoredUid[10] = {}, ignoredLength = 0;
      const bool stillPresent = nfc.readPassiveTargetID(PN532_MIFARE_ISO14443A,
                                                        ignoredUid, &ignoredLength, 35);
      if (stillPresent) {
        tagAbsentSince = 0;
      } else if (!tagAbsentSince) {
        tagAbsentSince = millis();
      } else if (millis() - tagAbsentSince >= 250) {
        awaitingTagRemoval = false;
        tagAbsentSince = 0;
      }
    } else {
      scanAndDisplayTag(35);
    }
  }
  if (!otaInProgress) {
    serviceWifi();
    finishQidiJob();
  }
  if(webStarted)server.handleClient();
  if(integrationUiRefreshPending){integrationUiRefreshPending=false;u1WaitingForTag=false;tagPopupVisible=false;ui::closeU1TagWait();ui::closeResult();showScreen(Screen::Home);}
  static const uint32_t dimTimeoutMs[] = {10000,20000,30000,60000,120000,300000,600000,0};
  if(!otaInProgress && dimEnabled && !displayDimmed && dimTimeoutChoice < 8 && dimTimeoutMs[dimTimeoutChoice] && millis()-lastInteractionAt>=dimTimeoutMs[dimTimeoutChoice]) { ledcWrite(BACKLIGHT_CHANNEL,displayBrightness*dimPercent/100*255/100); displayDimmed=true; }
  delay(otaInProgress ? 1 : 5);
}
