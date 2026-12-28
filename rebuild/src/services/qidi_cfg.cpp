#include "qidi_parse.h"
#include <Arduino.h>
#include "sd_card.h"
#include <SD.h>
#include <SPIFFS.h>
#include <esp_partition.h>
#include <sd_diskio.h>
#include <ff.h>
#include <diskio.h>
#include <dirent.h>
#include <sys/stat.h>

namespace boxrfid {
namespace {
constexpr char CFG_PATH[] = "/qidi/officiall_filas_list.cfg";
constexpr char TEMP[] = "/qidi/boxrfid.tmp";
constexpr char BACKUP[] = "/qidi/boxrfid.bak";
constexpr uint8_t CS = 5;
constexpr unsigned FREQ = 4000000;
SPIClass sdSpi(VSPI);
bool flashReady = false, storageOnSd = false;
void (*pauseTouchBus)() = nullptr;
void (*restoreTouchBus)() = nullptr;

// SD and touch share VSPI. Even a failed mount must hand the bus back.
struct CardSession {
  CardSession() {
    if (pauseTouchBus) pauseTouchBus();
    pinMode(CS, OUTPUT);
    digitalWrite(CS, HIGH);
    sdSpi.begin(18,19,23,CS);
  }
  bool mount() { return SD.begin(CS,sdSpi,FREQ,"/sd",4,false); }
  ~CardSession() {
    SD.end();
    sdSpi.end();
    if (restoreTouchBus) restoreTouchBus();
  }
};


bool mountFlash() {
  if (SPIFFS.begin(false)) return true;
  // Never format an existing but unreadable filesystem.
  auto* p = esp_partition_find_first(ESP_PARTITION_TYPE_DATA, ESP_PARTITION_SUBTYPE_DATA_SPIFFS, "spiffs");
  if (!p) return false;
  uint8_t buf[512];
  for (size_t pos=0; pos<p->size; pos+=sizeof(buf)) {
    if (esp_partition_read(p,pos,buf,sizeof(buf)) != ESP_OK) return false;
    for (auto v:buf) if (v!=0xff) return false;
  }
  return SPIFFS.format() && SPIFFS.begin(false);
}

bool readStored(fs::FS& fs) {
  if (!fs.exists(CFG_PATH) && fs.exists(BACKUP)) fs.rename(BACKUP,CFG_PATH);
  if (!fs.exists(CFG_PATH)) return false;
  File f = fs.open(CFG_PATH, FILE_READ);
  size_t size = f ? f.size() : 0;
  if (!size || size > kQidiCfgMaxBytes) return false;
  std::unique_ptr<uint8_t[]> data(new (std::nothrow) uint8_t[size]);
  if (!data || f.read(data.get(),size)!=size) return false;
  f.close();
  std::unique_ptr<Catalog> catalog;
  if (parseCatalog(reinterpret_cast<const char*>(data.get()), size, catalog)!=CfgResult::Ok) return false;
  activateCatalog(std::move(catalog));
  return true;
}

bool saveStored(fs::FS& fs, const char* data, size_t length) {
  if (&fs==&SD && !fs.exists("/qidi") && !fs.mkdir("/qidi")) return false;
  File f=fs.open(TEMP, FILE_WRITE);
  if (!f) return false;
  bool ok=f.write(reinterpret_cast<const uint8_t*>(data),length)==length;
  f.close();
  File check=fs.open(TEMP,FILE_READ);
  ok=ok && check && check.size()==length;
  uint8_t buf[256];
  for (size_t pos=0; ok && pos<length; pos+=sizeof(buf)) {
    const size_t n=std::min(sizeof(buf),length-pos);
    ok=check.read(buf,n)==n && memcmp(data+pos,buf,n)==0;
  }
  check.close();
  if (!ok) { fs.remove(TEMP); return false; }
  const bool previous=fs.exists(CFG_PATH);
  if (previous) {
    if (fs.exists(BACKUP) && !fs.remove(BACKUP)) return false;
    if (!fs.rename(CFG_PATH,BACKUP)) return false;
  }
  if (!fs.rename(TEMP,CFG_PATH)) {
    if (previous) fs.rename(BACKUP,CFG_PATH);
    return false;
  }
  if (fs.exists(BACKUP)) fs.remove(BACKUP);
  return true;
}

bool removeStored(fs::FS& fs) {
  for (auto path : {BACKUP,CFG_PATH}) if (fs.exists(path) && !fs.remove(path)) return false;
  return true;
}

struct CardInfo {
  uint32_t sectors=0, signature=0;
  sdcard_type_t type=CARD_NONE;
};
CardInfo selected;
String formatToken;
uint32_t tokenTime=0;

// Obtain the actual FatFs drive from the SD driver, including for a card
// with no mountable FAT filesystem. Never assume that SD is drive zero.
struct RawCard {
  uint8_t drive=sdcard_init(CS,&sdSpi,FREQ);
  ~RawCard() { if (drive<FF_VOLUMES) sdcard_uninit(drive); }
  bool probe(CardInfo& info) {
    if (drive>=FF_VOLUMES || disk_initialize(drive)!=0) return false;
    info.type=sdcard_type(drive);
    info.sectors=sdcard_num_sectors(drive);
    uint8_t first[512];
    if (!info.sectors || !sd_read_raw(drive,first,0)) return false;
    for (uint8_t b:first) info.signature=info.signature*33u+b;
    return true;
  }
};

bool listDirectory(const String& path, unsigned offset, JsonDocument& out) {
  String base="/sd"+path;
  DIR* dir=opendir(base.c_str());
  if (!dir) return false;
  JsonArray entries=out["entries"].to<JsonArray>();
  unsigned index=0;
  while (auto* e=readdir(dir)) {
    if (!strcmp(e->d_name,".") || !strcmp(e->d_name,"..")) continue;
    if (index++<offset) continue;
    if (entries.size()>=12) { out["more"]=true; break; }
    JsonObject item=entries.add<JsonObject>();
    item["name"]=String(e->d_name);
    bool folder=e->d_type==DT_DIR;
    item["dir"]=folder;
    struct stat st{};
    const String full=base+(path=="/"?"":"/")+e->d_name;
    if (stat(full.c_str(),&st)==0) {
      if (!folder) item["size"]=st.st_size;
      item["modified"]=static_cast<int64_t>(st.st_mtime);
    }
  }
  closedir(dir);
  return !out.overflowed();
}
} // namespace

void qidiCfgSetTouchBusCallbacks(void (*pause)(),void (*restore)()) {
  pauseTouchBus=pause;
  restoreTouchBus=restore;
}

bool qidiCfgBegin() {
  flashReady=mountFlash();
  {
    CardSession card;
    storageOnSd=card.mount() && readStored(SD);
  }
  return storageOnSd || (flashReady && readStored(SPIFFS));
}

CfgResult qidiCfgImport(const char* cfg,size_t length) {
  std::unique_ptr<Catalog> next;
  auto result=parseCatalog(cfg,length,next);
  if (result!=CfgResult::Ok) return result;
  bool onSd=false;
  {
    CardSession card;
    if (card.mount()) {
      onSd=saveStored(SD,cfg,length);
      // An older card file would take precedence again after reboot.
      if (!onSd && (SD.exists(CFG_PATH) || SD.exists(BACKUP))) return CfgResult::Storage;
    }
  }
  if (!onSd && (!flashReady || !saveStored(SPIFFS,cfg,length))) return CfgResult::Storage;
  storageOnSd=onSd;
  activateCatalog(std::move(next));
  return CfgResult::Ok;
}

bool qidiCfgReset() {
  CardSession card;
  if (card.mount() ? !removeStored(SD) : storageOnSd) return false;
  if (flashReady && !removeStored(SPIFFS)) return false;
  activateCatalog(nullptr);
  storageOnSd=false;
  return true;
}
const char* qidiCfgStorageName() { return storageOnSd ? "SD" : "Flash"; }

bool sdAppendLog(const char* data, size_t length) {
  if (!data || !length) return false;
  CardSession card;
  if (!card.mount()) return false;
  File f = SD.open("/boxrfid-log.txt", FILE_APPEND);
  if (!f) return false;
  // Keep the existing file intact when the limit is reached.
  if (f.size() + length > 256 * 1024) { f.close(); return false; }
  bool ok = f.write(reinterpret_cast<const uint8_t*>(data), length) == length;
  f.close();
  return ok;
}

bool sdContents(const String& path,unsigned offset,JsonDocument& out) {
  formatToken="";
  if (!path.startsWith("/") || path.length()>240 || path.indexOf("..")>=0 ||
      path.indexOf('\\')>=0 || path.indexOf(':')>=0 || strlen(path.c_str())!=path.length() || offset>65535) return false;
  CardSession card;
  selected={};
  {
    RawCard raw;
    if (!raw.probe(selected)) { out["present"]=false; return true; }
  }
  out["present"]=true;
  out["type"]=selected.type==CARD_SDHC?"SDHC/SDXC":selected.type==CARD_MMC?"MMC":"SD";
  out["capacity"]=uint64_t(selected.sectors)*512;
  const bool mounted=card.mount();
  out["mounted"]=mounted;
  if (mounted) {
    out["total"]=SD.totalBytes();
    out["used"]=SD.usedBytes();
    if (!listDirectory(path,offset,out)) return false;
  }
  tokenTime=millis();
  formatToken=String(esp_random(),HEX)+String(esp_random(),HEX);
  out["token"]=formatToken;
  return !out.overflowed();
}

bool sdFormat(const String& confirmation) {
  if (formatToken.isEmpty() || confirmation!="FORMAT:"+formatToken || millis()-tokenTime>120000) return false;
  formatToken="";
  CardSession card;
  {
    RawCard raw;
    CardInfo current;
    if (!raw.probe(current) || current.sectors!=selected.sectors || current.type!=selected.type ||
        current.signature!=selected.signature) return false;
    std::unique_ptr<BYTE[]> work(new (std::nothrow) BYTE[FF_MAX_SS]);
    char drive[]={char('0'+raw.drive),':',0};
    if (!work || f_mkfs(drive,FM_FAT|FM_FAT32,0,work.get(),FF_MAX_SS)!=FR_OK) return false;
  }
  if (storageOnSd) {
    storageOnSd=false;
    activateCatalog(nullptr);
    if (flashReady) readStored(SPIFFS);
  }
  return card.mount() && SD.totalBytes()>0;
}
} // namespace boxrfid
