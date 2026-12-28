#include "integration.h"
#include <HTTPClient.h>
#include <WiFi.h>
#include <ESPmDNS.h>
#include <strings.h>
#include <ctype.h>
#include <new>
#include <memory>
#include <limits.h>
#include "../ui/palette.h"
#include "qidi_cfg.h"

namespace boxrfid { namespace integration {
namespace {
bool normalizeUid(const char* first,const char* last,char (&out)[21]);
bool uidListHas(const char* value,const char* wanted,bool& valid,bool paddedQidi);
bool appendUidCsv(char* list,size_t capacity,const char* source);
bool uidListEquals(const char* actual,const char* wanted);
String baseUrl(String url) { url.trim(); while (url.endsWith("/")) url.remove(url.length()-1); return url; }
bool validUrl(const String& url) { return url.startsWith("http://") && url.length() > 7 && url.indexOf('@')<0 && url.indexOf('#')<0 && url.indexOf(' ')<0; }
// ArduinoJson's Stream reader restarts its timeout for every byte. On a poor
// connection this can keep a worker alive indefinitely despite slow progress.
// This reader bounds both the idle time and the whole response, and yields so
// the ESP32 network and idle tasks continue to run.
class NetworkReader {
 public:
  NetworkReader(WiFiClient& client, uint32_t idleMs, uint32_t totalMs)
    : client_(client), start_(millis()), last_(start_), idleMs_(idleMs), totalMs_(totalMs) {}
  int read() {
    while (uint32_t(millis()-start_) < totalMs_ && uint32_t(millis()-last_) < idleMs_) {
      if (client_.available() > 0) {
        int c=client_.read();
        if(c>=0) {last_=millis();return c;}
      }
      if (!client_.connected() || WiFi.status()!=WL_CONNECTED) break;
      delay(1);
    }
    return -1;
  }
  size_t readBytes(char* out,size_t length) {
    size_t n=0;
    while(n<length) {int c=read();if(c<0)break;out[n++]=static_cast<char>(c);}
    return n;
  }
 private:
  WiFiClient& client_;
  uint32_t start_,last_,idleMs_,totalMs_;
};
String printerBase(const Config& c) {
  String host=c.u1Host; host.trim();
  if (!host.length() || !c.u1Port || host.indexOf('/')>=0 || host.indexOf('@')>=0 || host.indexOf(' ')>=0 || host.indexOf('#')>=0) return String();
  if (host.endsWith(".local")) {
    IPAddress address=MDNS.queryHost(host.substring(0,host.length()-6),2000);
    if (!address) return String();
    host=address.toString();
  }
  return String("http://")+host+":"+c.u1Port;
}
int getJson(const String& url, JsonDocument& out, uint32_t timeout, JsonDocument* filter=nullptr) {
  if (!validUrl(url)) return Invalid;
  if (WiFi.status()!=WL_CONNECTED) return Transport;
  WiFiClient client; HTTPClient http;
  if (!http.begin(client,url)) return Transport;
  const uint32_t idleMs=timeout<1000?1000:timeout>15000?15000:timeout;
  http.setConnectTimeout(static_cast<int32_t>(idleMs));
  http.setTimeout(static_cast<uint16_t>(idleMs)); const int code=http.GET();
  if (code != 200) { http.end(); return code>0?code:Transport; }
  NetworkReader reader(client,idleMs,idleMs<7500?idleMs*2:15000);
  DeserializationError err = filter ? deserializeJson(out,reader,DeserializationOption::Filter(*filter)) : deserializeJson(out,reader);
  http.end();
  if (err==DeserializationError::EmptyInput || err==DeserializationError::IncompleteInput) return Transport;
  return err ? Invalid : Ok;
}
int postJson(const String& url,const JsonDocument& body,uint32_t timeout,bool checkOk) {
  WiFiClient client; HTTPClient http;
  if (!validUrl(url)||!http.begin(client,url)) return Transport;
  http.setTimeout(timeout); http.addHeader("Content-Type","application/json");
  String payload; serializeJson(body,payload); const int code=http.POST(payload);
  if (code!=200) { http.end(); return code>0?code:Transport; }
  JsonDocument reply; auto err=deserializeJson(reply,http.getStream()); http.end();
  if (err || !reply["error"].isNull()) return Rejected;
  if (checkOk && strcmp(reply["result"] | "", "ok")) return Rejected;
  return Ok;
}
void spoolFields(JsonObjectConst o,Spool& s) {
  s=Spool{}; s.id=o["id"]|0; JsonObjectConst f=o["filament"];
  if (!o["remaining_weight"].isNull()) s.remaining=o["remaining_weight"].as<float>();
  strlcpy(s.vendor,f["vendor"]["name"]|"",sizeof(s.vendor));
  strlcpy(s.material,f["material"]|"",sizeof(s.material));
  strlcpy(s.name,f["name"]|"",sizeof(s.name));
  const char* variant=f["extra"]["variant"]|"";
  if (*variant=='"') {
    JsonDocument decoded;
    if (!deserializeJson(decoded,variant) && decoded.is<const char*>())
      strlcpy(s.variant,decoded.as<const char*>(),sizeof(s.variant));
  } else strlcpy(s.variant,variant,sizeof(s.variant));
  strlcpy(s.color,f["color_hex"]|"",sizeof(s.color));
}
void spoolFilter(JsonObject f, bool uidFields=false) {
  f["id"]=true; f["archived"]=true; f["remaining_weight"]=true; f["filament"]["vendor"]["name"]=true;
  f["filament"]["material"]=true; f["filament"]["name"]=true; f["filament"]["color_hex"]=true;
  f["filament"]["extra"]["variant"]=true;
  if(uidFields) { f["tags"][0]["uid"]=true; f["extra"]["rfid_tag"]=true; f["extra"]["card_uids"]=true; }
}
bool spoolUidMappingIncomplete(JsonObjectConst item) {
  char native[320]="",card[320]="",rfid[320]="";unsigned nativeCount=0;
  JsonVariantConst tags=item["tags"];
  if(!tags.isNull() && !tags.is<JsonArrayConst>())return true;
  if(tags.is<JsonArrayConst>()) for(JsonVariantConst tag:tags.as<JsonArrayConst>()) {
    if(!tag.is<JsonObjectConst>() || !tag["uid"].is<const char*>())return true;
    if(!appendUidCsv(native,sizeof(native),tag["uid"].as<const char*>()))return true;
    ++nativeCount;
  }
  JsonObjectConst extra=item["extra"];
  for(const char* key:{"card_uids","rfid_tag"}) {
    JsonVariantConst value=extra[key];
    if(!value.isNull() && !value.is<const char*>())return true;
    char* out=!strcmp(key,"card_uids")?card:rfid;
    if(value.is<const char*>() && !appendUidCsv(out,320,value.as<const char*>()))return true;
  }
  if(!native[0] && !card[0] && !rfid[0])return true;
  unsigned uniqueCount=1;for(const char* p=native;*p;++p)if(*p==',')++uniqueCount;
  return !native[0] || nativeCount!=uniqueCount || !uidListEquals(card,native) || !uidListEquals(rfid,native);
}
// Keep only the fields used for display, preflight and confirmation. A filter
// limits memory as inventories and unrelated printer objects grow.
void stateFilter(JsonDocument& filter) {
  JsonObject s=filter["result"]["status"].to<JsonObject>();
  s["print_stats"]["state"]=true;
  JsonObject c=s["print_task_config"].to<JsonObject>();
  const char* arrays[]={"filament_exist","filament_spool_id","filament_type", "filament_sub_type","filament_color_rgba","filament_vendor"};
  for(const char* key:arrays)c[key][0]=true;
  JsonObject info=s["filament_detect"]["info"].to<JsonArray>().add<JsonObject>();
  const char* fields[]={"VENDOR","MAIN_TYPE","SUB_TYPE","RGB_1","ALPHA","HOTEND_MIN_TEMP","HOTEND_MAX_TEMP","BED_TEMP","CARD_UID"};
  for(const char* key:fields) { if(!strcmp(key,"CARD_UID"))info[key][0]=true; else info[key]=true; }
  for(unsigned i=0;i<4;i++){char name[40];snprintf(name,sizeof(name),"filament_motion_sensor e%u_filament",i);s[name]["filament_detected"]=true;}
}
String queryPath(bool direct) {
  String path=direct ? "/printer/objects/query?print_stats&filament_detect=info" :
    "/printer/objects/query?print_stats&filament_detect=info&print_task_config=filament_exist,filament_spool_id,filament_type,filament_sub_type,filament_color_rgba,filament_vendor";
  for(unsigned i=0;i<4;i++)path+=String("&filament_motion_sensor%20e")+i+"_filament=filament_detected";
  return path;
}
int stateDoc(const String& base, JsonDocument& doc, uint32_t timeout, bool direct=false) {
  if (!base.length()) return Invalid;
  JsonDocument filter; stateFilter(filter);
  int result=getJson(base+queryPath(direct),doc,timeout,&filter); if(result!=Ok)return result;
  auto status=doc["result"]["status"];
  if (!status["print_stats"]["state"].is<const char*>()) return Invalid;
  if(!direct && (!status["filament_detect"]["info"].is<JsonArrayConst>() || status["filament_detect"]["info"].size()<4))return Invalid;
  return Ok;
}
// Hash directly into a fixed-size accumulator instead of allocating a copy of
// the current record. It is an accidental-change guard, not authentication.
class HashPrint : public Print {
public:
  uint32_t value=2166136261U;
  using Print::write;
  size_t write(uint8_t c) override { value=(value^c)*16777619U; return 1; }
};
uint32_t confirmationValue(const String& base,uint8_t head,const String& target,JsonObjectConst status) {
  HashPrint h; h.print(base); h.print(':'); h.print(head); h.print(':'); h.print(target); h.print(':');
  serializeJson(status,h);
  return h.value ? h.value : 1;
}
bool safePrinterState(const char* state) {
  // Klipper print_stats uses standby and complete; unknown/paused/error are
  // deliberately rejected because a job can still be active.
  return !strcmp(state,"standby") || !strcmp(state,"complete") || !strcmp(state,"idle") || !strcmp(state,"ready");
}
int checkTarget(const String& base,uint8_t head,const String& target,uint32_t& confirmation,uint32_t timeout,bool direct=false) {
  if(head>=4)return Invalid; JsonDocument doc; int code=stateDoc(base,doc,timeout,direct); if(code!=Ok)return code;
  JsonObjectConst status=doc["result"]["status"];
  if (!safePrinterState(status["print_stats"]["state"] | "")) return Printing;
  char sensor[40]; snprintf(sensor,sizeof(sensor),"filament_motion_sensor e%u_filament",unsigned(head));
  auto physical=status[sensor]["filament_detected"];
  if(!physical.is<bool>())return SensorUnknown;
  bool loaded=physical.as<bool>();
  if(!direct) {
    auto present=status["print_task_config"]["filament_exist"][head];
    if (!present.is<bool>() && !(present.is<int>() && (present.as<int>()==0 || present.as<int>()==1))) return SensorUnknown;
    if(present.as<bool>()!=loaded)return SensorUnknown;
  }
  if (loaded) {
    uint32_t wanted=confirmationValue(base,head,target,status);
    if (confirmation!=wanted) { confirmation=wanted; return ConfirmRequired; }
  }
  confirmation=0; return Ok;
}
bool parseOptionalInt(const char* text, long limit, long& result) {
  result=-1; if(!text || !*text)return true;
  long value=0; for(const unsigned char* p=(const unsigned char*)text;*p;++p) {
    if(!isdigit(*p))return false;
    value=value*10+(*p-'0'); if(value>limit)return false;
  }
  result=value; return true;
}
bool sameServer(const String& printer,const String& spoolman,uint32_t timeout) {
  JsonDocument filter,doc; filter["result"]["config"]["spoolman"]["server"]=true;
  return getJson(printer+"/server/config",doc,timeout,&filter)==Ok && baseUrl(String(doc["result"]["config"]["spoolman"]["server"]|""))==spoolman;
}
}
int spoolHealth(const Config& c,uint32_t timeout) { JsonDocument doc; return getJson(baseUrl(c.spoolmanUrl)+"/api/v1/health",doc,timeout); }
int spoolToTag(const Spool& spool, TagFormat format, OpenSpoolTier tier,
               TagRecord& out, QidiIndices& indices) {
  if (!spool.vendor[0] || !spool.material[0] || !spool.color[0]) return Invalid;
  const char* color = spool.color[0]=='#' ? spool.color+1 : spool.color;
  const size_t n=strlen(color);
  if(n!=6 && n!=8)return Invalid;
  for(size_t i=0;i<n;++i)if(!isxdigit(static_cast<unsigned char>(color[i])))return Invalid;
  unsigned long rgb=strtoul(color,nullptr,16);
  if(n==8)rgb>>=8;
  TagRecord result{}; QidiIndices selected{};
  result.format=format; result.qidiModel=QidiModel::Plus4;
  strlcpy(result.brand,spool.vendor,sizeof(result.brand));
  strlcpy(result.material,spool.material,sizeof(result.material));
  result.colorHex[0]='#';
  for(size_t i=0;i<n;++i)result.colorHex[i+1]=toupper(static_cast<unsigned char>(color[i]));
  result.colorHex[n+1]=0;
  if(format==TagFormat::OpenSpoolNtag) {
    if(tier!=OpenSpoolTier::Basic && tier!=OpenSpoolTier::Standard && tier!=OpenSpoolTier::Extended)return Invalid;
    result.openSpoolTier=tier;
    if(tier!=OpenSpoolTier::Basic)strlcpy(result.subtype,spool.variant,sizeof(result.subtype));
  } else if(format==TagFormat::QidiMifareClassic) {
    if(n==8 && strcasecmp(color+6,"FF"))return Invalid;
    const auto materials=materialCatalog(format);
    int material=-1, colorIndex=-1, vendorId=-1, vendorIndex=-1;
    for(unsigned i=0;i<materials.count;++i)if(materials.items[i].name && !strcasecmp(materials.items[i].name,spool.material)) {
      if(material>=0)return Invalid;
      material=i;
    }
    for(unsigned i=0;i<ui::colorCount(format);++i) {
      const auto choice=ui::colorChoice(format,i);
      if(choice.qidiId && choice.rgb==rgb) {if(colorIndex>=0)return Invalid; colorIndex=i;}
    }
    // The QIDI picker always starts with QIDI and Generic, followed by custom
    // vendor IDs in ascending order, matching populateWriteView().
    unsigned picker=2;
    for(unsigned id=0;id<256;++id) {
      const char* name=qidiManufacturerName(static_cast<uint8_t>(id));
      if(!name)continue;
      unsigned idx;
      if(id==0)idx=1; else if(id==1)idx=0;
      else {if(!qidiCfgUsingCustom() || !qidiCfgVendor(static_cast<uint8_t>(id)) || picker>=48)continue; idx=picker++;}
      if(!strcasecmp(name,spool.vendor)) {if(vendorId>=0)return Invalid; vendorId=id; vendorIndex=idx;}
    }
    if(material<0 || colorIndex<0 || vendorId<0)return Invalid;
    selected.manufacturer=vendorIndex; selected.material=material; selected.color=colorIndex;
    result.hasQidiIds=true; result.qidiManufacturerId=vendorId;
    result.qidiMaterialId=materials.items[material].id;
    result.qidiColorId=ui::colorChoice(format,colorIndex).qidiId;
    result.openSpoolTier=OpenSpoolTier::Unknown;
    snprintf(result.colorHex,sizeof(result.colorHex),"#%06lX",rgb);
  } else return Invalid;
  out=result; indices=selected; return Ok;
}
int spoolPage(const Config& c,unsigned offset,Spool* out,unsigned capacity,unsigned& count,uint32_t timeout,bool unlinkedOnly,bool* pageDone) {
  count=0; if(!out || !capacity || capacity>32) return Invalid;
  JsonDocument filter,doc; spoolFilter(filter.to<JsonArray>().add<JsonObject>(),unlinkedOnly);
  String url=baseUrl(c.spoolmanUrl)+"/api/v1/spool?allow_archived=false&limit="+capacity+"&offset="+offset+"&sort=id:asc";
  int code=getJson(url,doc,timeout,&filter); if(code!=Ok)return code;
  if(!doc.is<JsonArrayConst>() || doc.size()>capacity)return Invalid;
  if(pageDone)*pageDone=doc.size()<capacity;
  for(JsonObjectConst item:doc.as<JsonArrayConst>()) {
    if((item["id"]|0)<=0 || (item["archived"]|false)) return Invalid;
    if(unlinkedOnly && !spoolUidMappingIncomplete(item))continue;
    JsonObjectConst fil=item["filament"];
    const char* vendor=fil["vendor"]["name"]|"";
    const char* material=fil["material"]|"";
    if(strlen(vendor)>=sizeof(out[0].vendor) || strlen(material)>=sizeof(out[0].material))return Invalid;
    spoolFields(item,out[count++]);
    if(count>1 && out[count-1].id<=out[count-2].id)return Invalid;
  }
  return Ok;
}

int spoolBrowse(const Config& c,BrowseKind kind,const char* vendor,const char* material,
                unsigned page,BrowsePage& result,uint32_t timeout,bool unlinkedOnly) {
  result=BrowsePage{};
  if(kind!=BrowseKind::Vendors && (!vendor || !*vendor))return Invalid;
  if(kind==BrowseKind::Spools && (!material || !*material))return Invalid;
  if(page>UINT_MAX/6)return Invalid;
  constexpr unsigned batchSize=12;
  std::unique_ptr<Spool[]> batch(new(std::nothrow) Spool[batchSize]);
  if(!batch)return Transport;
  const uint32_t start=millis();
  // Bounded heap irrespective of inventory size. For unique names, each pass
  // selects at most seven next names in lexical order, avoiding a fixed-size
  // catalog which would silently omit later manufacturers or materials.
  char after[48] = {};
  for(unsigned pass=0;pass<=(kind==BrowseKind::Spools?0:page);++pass) {
    char names[7][48] = {};unsigned found=0, matched=0, offset=0;int lastId=0;
    for(;;) {
      if(uint32_t(millis()-start)>30000U)return Transport;
      unsigned count=0;
      uint32_t remaining=30000U-uint32_t(millis()-start);
      uint32_t pageTimeout=timeout<remaining?timeout:remaining;
      bool pageDone=false;
      int code=spoolPage(c,offset,batch.get(),batchSize,count,pageTimeout,unlinkedOnly,&pageDone);
      // Repeating a read is safe; never return a partially parsed page as a
      // complete inventory. One retry allows transient WLAN loss to recover.
      if(code==Transport && uint32_t(millis()-start)<28000U && WiFi.status()==WL_CONNECTED) {
        delay(150);
        remaining=30000U-uint32_t(millis()-start);
        pageTimeout=timeout<remaining?timeout:remaining;
        code=spoolPage(c,offset,batch.get(),batchSize,count,pageTimeout,unlinkedOnly,&pageDone);
      }
      if(code!=Ok)return code;
      for(unsigned i=0;i<count;++i) {
        const Spool& item=batch[i];
        if(item.id<=lastId)return Invalid;
        lastId=item.id;
        if(kind!=BrowseKind::Vendors && strcasecmp(item.vendor,vendor))continue;
        if(kind==BrowseKind::Spools && strcasecmp(item.material,material))continue;
        if(kind==BrowseKind::Spools) {
          if(matched++ < page*6U)continue;
          if(result.count<6)result.items[result.count++]=item;
          else {result.hasNext=true;return Ok;}
          continue;
        }
        const char* name=kind==BrowseKind::Vendors?item.vendor:item.material;
        if(!*name || (*after && strcasecmp(name,after)<=0))continue;
        unsigned pos=0;while(pos<found && strcasecmp(names[pos],name)<0)++pos;
        if(pos<found && !strcasecmp(names[pos],name))continue;
        if(pos>=7)continue;
        if(found<7)++found;
        for(unsigned j=found-1;j>pos;--j)strlcpy(names[j],names[j-1],sizeof(names[j]));
        strlcpy(names[pos],name,sizeof(names[pos]));
      }
      if(pageDone)break;
      if(offset>UINT_MAX-batchSize)return Invalid;
      offset+=batchSize;
    }
    if(kind==BrowseKind::Spools)return Ok;
    if(pass==page) {
      result.count=found<6?found:6;result.hasNext=found>6;
      for(unsigned i=0;i<result.count;++i) {
        char* dest=kind==BrowseKind::Vendors?result.items[i].vendor:result.items[i].material;
        strlcpy(dest,names[i],48);
      }
      return Ok;
    }
    if(found<=6)return Ok;
    strlcpy(after,names[5],sizeof(after));
  }
  return Ok;
}
int spoolGet(const Config& c,int id,Spool& out,uint32_t timeout) {
  if(id<=0)return Invalid; JsonDocument filter,doc; spoolFilter(filter.to<JsonObject>(),true);
  int code=getJson(baseUrl(c.spoolmanUrl)+"/api/v1/spool/"+id,doc,timeout,&filter);
  if(code!=Ok)return code; if((doc["id"]|0)!=id || (doc["archived"]|false))return Unavailable;
  spoolFields(doc.as<JsonObjectConst>(),out);
  JsonVariantConst tags=doc["tags"]; if(tags.is<JsonArrayConst>())for(JsonVariantConst tag:tags.as<JsonArrayConst>()) {
    const char* uid=tag["uid"]|"";if(!*uid)continue;
    const size_t used=strlen(out.tagUids),n=strlen(uid);if(used+n+(used?2:0)>=sizeof(out.tagUids))break;
    if(used)strlcat(out.tagUids,", ",sizeof(out.tagUids));strlcat(out.tagUids,uid,sizeof(out.tagUids));out.hasTags=true;
  }
  for(const char* key:{"card_uids","rfid_tag"}) {const char* raw=doc["extra"][key]|"";if(!*raw||!strcmp(raw,"\"\""))continue;out.hasTags=true;
    if(!out.tagUids[0]){const char* value=raw;size_t n=strlen(raw);if(n>=2&&raw[0]=='"'&&raw[n-1]=='"'){++value;n-=2;}if(n<sizeof(out.tagUids)){memcpy(out.tagUids,value,n);out.tagUids[n]=0;}}
  }
  return Ok;
}

namespace {
// UID fields are hexadecimal byte strings, sometimes separated by spaces,
// colons or hyphens and sometimes wrapped in Spoolman's JSON string quotes.
bool normalizeUid(const char* first,const char* last,char (&out)[21]) {
  size_t used=0;
  for(const char* p=first;p<last;++p) {
    const unsigned char c=static_cast<unsigned char>(*p);
    if(isxdigit(c)){if(used>=sizeof(out)-1)return false;out[used++]=toupper(c);}
    else if(c!=' ' && c!='\t' && c!='\r' && c!='\n' && c!=':' && c!='-' && c!='"')return false;
  }
  out[used]=0;
  return used==8 || used==14 || used==16 || used==20;
}
bool uidListHas(const char* value,const char* wanted,bool& valid,bool paddedQidi=false) {
  if(!value)return false;
  bool found=false;
  const char* segment=value;
  while(*segment){
    const char* end=strchr(segment,',');if(!end)end=segment+strlen(segment);
    char normalized[21];
    if(normalizeUid(segment,end,normalized)) {
      if(!strcmp(normalized,wanted))found=true;
      // SpoolmanScale supports the Bambu plugin's 16-digit representation of
      // a 4-byte chip only in its dedicated bambu_tag1/2 fields.
      if(paddedQidi && strlen(wanted)==8 && strlen(normalized)==16 && !strncmp(normalized,wanted,8))found=true;
    } else for(const char* p=segment;p<end;++p) {
      if(*p!=' ' && *p!='\t' && *p!='\r' && *p!='\n' && *p!='"') {valid=false;break;}
    }
    if(!*end)break;segment=end+1;
  }
  return found;
}
}

int spoolFindUid(const Config& config,const char* uid,Spool& out,uint32_t timeout) {
  if(!uid)return Invalid;
  char wanted[21];
  if(!normalizeUid(uid,uid+strlen(uid),wanted) ||
     (strlen(wanted)!=8 && strlen(wanted)!=14 && strlen(wanted)!=20))return Invalid;
  const String root=baseUrl(config.spoolmanUrl);
  if(!validUrl(root))return Invalid;
  constexpr unsigned pageSize=12;
  unsigned offset=0;long expected=-1;int lastId=0, matchedId=0;Spool match{};
  const uint32_t started=millis();
  for(;;) {
    if(uint32_t(millis()-started)>=30000U || WiFi.status()!=WL_CONNECTED)return Transport;
    const uint32_t elapsed=uint32_t(millis()-started), left=elapsed<30000U?30000U-elapsed:0;
    uint32_t idle=timeout<1000?1000:timeout>15000?15000:timeout;
    if(idle>left)idle=left;
    WiFiClient client;HTTPClient http;
    const String url=root+"/api/v1/spool?allow_archived=true&limit="+pageSize+"&offset="+offset+"&sort=id:asc";
    if(!http.begin(client,url))return Transport;
    const char* headers[]={"x-total-count"};http.collectHeaders(headers,1);
    http.setConnectTimeout(static_cast<int32_t>(idle));http.setTimeout(static_cast<uint16_t>(idle));
    const int code=http.GET();
    if(code!=200){http.end();return code>0?code:Transport;}
    String totalHeader=http.header("x-total-count");char* end=nullptr;
    long total=strtol(totalHeader.c_str(),&end,10);
    if(totalHeader.isEmpty() || !end || *end || total<0 || (expected>=0 && expected!=total)) {http.end();return Invalid;}
    expected=total;
    JsonDocument filter,doc;
    JsonObject itemFilter=filter.to<JsonArray>().add<JsonObject>();spoolFilter(itemFilter);
    itemFilter["tags"][0]["uid"]=true;
    const char* fields[]={"rfid_tag","card_uids"};
    for(const char* field:fields)itemFilter["extra"][field]=true;
    NetworkReader reader(client,idle,idle<7500?idle*2:15000);
    const auto error=deserializeJson(doc,reader,DeserializationOption::Filter(filter));http.end();
    if(error==DeserializationError::EmptyInput || error==DeserializationError::IncompleteInput)return Transport;
    if(error || !doc.is<JsonArrayConst>())return Invalid;
    const unsigned remaining=offset<=unsigned(total)?unsigned(total)-offset:0;
    const unsigned needed=remaining<pageSize?remaining:pageSize;
    if(doc.size()!=needed)return Invalid;
    for(JsonObjectConst item:doc.as<JsonArrayConst>()) {
      const int id=item["id"]|0;
      if(id<=lastId)return Invalid;
      lastId=id;bool found=false;
      JsonVariantConst tags=item["tags"];
      if(!tags.isNull() && !tags.is<JsonArrayConst>())return Invalid;
      for(JsonVariantConst element:tags.as<JsonArrayConst>()) {
        if(!element.is<JsonObjectConst>())return Invalid;
        JsonVariantConst idValue=element["uid"];
        if(!idValue.is<const char*>() || !*idValue.as<const char*>())return Invalid;
        bool valid=true;if(uidListHas(idValue.as<const char*>(),wanted,valid))found=true;
        if(!valid)return Invalid;
      }
      JsonObjectConst extra=item["extra"];
      if(!item["extra"].isNull() && extra.isNull())return Invalid;
      for(const char* field:fields) {
        JsonVariantConst value=extra[field];
        if(!value.isNull() && !value.is<const char*>())return Invalid;
        bool valid=true;
        if(uidListHas(value|"",wanted,valid))found=true;
        if(!valid)return Invalid;
      }
      if(found){if(matchedId && matchedId!=id)return UidAmbiguous;matchedId=id;spoolFields(item,match);}
    }
    offset+=needed;
    if(offset==unsigned(total))break;
    if(!needed || offset>UINT_MAX-pageSize)return Invalid;
  }
  if(!matchedId)return UidNotFound;
  out=match;return Ok;
}

namespace {
bool appendUidCsv(char* list,size_t capacity,const char* source) {
  if(!source || !*source)return true;
  const char* segment=source;
  while(*segment) {
    const char* end=strchr(segment,',');if(!end)end=segment+strlen(segment);
    char normalized[21];
    if(!normalizeUid(segment,end,normalized))return false;
    bool valid=true;if(!uidListHas(list,normalized,valid) || !valid) {
      size_t used=strlen(list);const size_t n=strlen(normalized);
      if(used+n+(used?1:0)>=capacity)return false;
      if(used)list[used++]=',';
      memcpy(list+used,normalized,n+1);
    }
    if(!*end)break;segment=end+1;
  }
  return true;
}
bool uidListEquals(const char* actual,const char* wanted) {
  if(!actual || !wanted)return false;
  char a[320]="",b[320]="";
  return appendUidCsv(a,sizeof(a),actual) && appendUidCsv(b,sizeof(b),wanted) && !strcmp(a,b);
}
bool readExtraUid(JsonObjectConst extra,const char* key,char* out,size_t size) {
  out[0]=0;JsonVariantConst v=extra[key];if(v.isNull())return true;
  if(!v.is<const char*>())return false;
  const char* raw=v.as<const char*>();size_t n=strlen(raw);
  // Spoolman text extras are JSON strings represented as text. Strip just the
  // outer pair; the value itself is the comma-separated UID list.
  if(n>=2 && raw[0]=='"' && raw[n-1]=='"'){++raw;n-=2;}
  if(n>=size)return false;memcpy(out,raw,n);out[n]=0;return true;
}
bool removeUidCsv(const char* source,const char* remove,char* out,size_t capacity) {
  out[0]=0;if(!source||!*source)return true;const char* segment=source;
  while(*segment){const char* end=strchr(segment,',');if(!end)end=segment+strlen(segment);char normalized[21];
    if(!normalizeUid(segment,end,normalized))return false;
    if(strcmp(normalized,remove)){size_t used=strlen(out),n=strlen(normalized);if(used+n+(used?1:0)>=capacity)return false;if(used)out[used++]=',';memcpy(out+used,normalized,n+1);}
    if(!*end)break;segment=end+1;
  }return true;
}
String encodedUid(const char* uid) {
  String encoded;const char* hex="0123456789ABCDEF";
  for(const uint8_t* p=reinterpret_cast<const uint8_t*>(uid);*p;++p){uint8_t c=*p;if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')encoded+=char(c);else{encoded+='%';encoded+=hex[c>>4];encoded+=hex[c&15];}}
  return encoded;
}
int deleteNativeUid(const String& root,int spoolId,const char* uid,uint32_t timeout) {
  WiFiClient client;HTTPClient http;if(!http.begin(client,root+"/api/v1/spool/"+spoolId+"/tag/"+encodedUid(uid)))return Transport;
  http.setConnectTimeout(timeout);http.setTimeout(timeout);const int response=http.sendRequest("DELETE");http.end();
  return response>=200&&response<300?Ok:(response>0?response:Transport);
}
int patchUidField(const String& root,int spoolId,const char* key,const char* list,uint32_t timeout) {
  JsonDocument body,encoded;encoded.set(list);String json;serializeJson(encoded,json);
  body["extra"][key]=json;String payload;serializeJson(body,payload);
  WiFiClient client;HTTPClient http;
  if(!http.begin(client,root+"/api/v1/spool/"+spoolId))return Transport;
  http.setConnectTimeout(timeout);http.setTimeout(timeout);http.addHeader("Content-Type","application/json");
  const int result=http.sendRequest("PATCH",payload);http.end();
  return result>=200 && result<300?Ok:(result>0?result:Transport);
}
}

static int syncSpoolUidSet(const Config& c,int spoolId,const char* normalized,uint32_t timeout) {
  if(spoolId<=0)return Invalid;
  const String root=baseUrl(c.spoolmanUrl);if(!validUrl(root))return Invalid;
  auto fetch=[&](JsonDocument& doc)->int {
    JsonDocument filter;JsonObject f=filter.to<JsonObject>();
    f["id"]=true;f["archived"]=true;f["tags"][0]["uid"]=true;
    f["extra"]["card_uids"]=true;f["extra"]["rfid_tag"]=true;
    return getJson(root+"/api/v1/spool/"+spoolId,doc,timeout,&filter);
  };
  JsonDocument doc;int code=fetch(doc);if(code!=Ok)return code;
  if((doc["id"]|0)!=spoolId || (doc["archived"]|false))return Unavailable;
  char list[320]="";JsonVariantConst tags=doc["tags"];
  if(!tags.isNull() && !tags.is<JsonArrayConst>())return Invalid;
  if(tags.is<JsonArrayConst>())for(JsonVariantConst tag:tags.as<JsonArrayConst>()) {
    if(!tag.is<JsonObjectConst>() || !tag["uid"].is<const char*>())return Invalid;
    if(!appendUidCsv(list,sizeof(list),tag["uid"].as<const char*>()))return Invalid;
  }
  JsonObjectConst extra=doc["extra"];char currentCard[320],currentRfid[320];
  if(!readExtraUid(extra,"card_uids",currentCard,sizeof(currentCard)) ||
     !readExtraUid(extra,"rfid_tag",currentRfid,sizeof(currentRfid)) ||
     !appendUidCsv(list,sizeof(list),currentCard) || !appendUidCsv(list,sizeof(list),currentRfid))return Invalid;
  if(normalized && !appendUidCsv(list,sizeof(list),normalized))return Invalid;
  if(!list[0])return Invalid;

  // Add every UID missing from Spoolman's native tag relation. This also
  // repairs older partial mappings where an extra field already held a UID.
  char pending[320];strlcpy(pending,list,sizeof(pending));char* segment=pending;
  while(*segment) {
    char* end=strchr(segment,',');if(end)*end=0;
    bool present=false;
    if(tags.is<JsonArrayConst>())for(JsonVariantConst tag:tags.as<JsonArrayConst>()) {
      bool valid=true;if(uidListHas(tag["uid"]|"",segment,valid) && valid){present=true;break;}
    }
    if(!present) {
      JsonDocument body;body["uid"]=segment;String payload;serializeJson(body,payload);
      WiFiClient client;HTTPClient http;
      if(!http.begin(client,root+"/api/v1/spool/"+spoolId+"/tag"))return Transport;
      http.setConnectTimeout(timeout);http.setTimeout(timeout);http.addHeader("Content-Type","application/json");
      const int nativeCode=http.POST(payload);http.end();
      if(nativeCode<200 || nativeCode>=300) {
        // A 409 can mean this UID was concurrently linked to this spool. The
        // final readback decides whether the state is now correct.
        if(nativeCode!=409)return nativeCode>0?nativeCode:Transport;
      }
    }
    if(!end)break;segment=end+1;
  }
  if(!uidListEquals(currentCard,list)){code=patchUidField(root,spoolId,"card_uids",list,timeout);if(code!=Ok)return code;}
  if(!uidListEquals(currentRfid,list)){code=patchUidField(root,spoolId,"rfid_tag",list,timeout);if(code!=Ok)return code;}
  JsonDocument verify;code=fetch(verify);if(code!=Ok)return code;
  char nativeList[320]="";unsigned nativeCount=0;
  JsonVariantConst verifyTags=verify["tags"];
  if(!verifyTags.is<JsonArrayConst>())return Invalid;
  for(JsonVariantConst tag:verifyTags.as<JsonArrayConst>()) {
    if(!tag.is<JsonObjectConst>() || !tag["uid"].is<const char*>())return Invalid;
    if(!appendUidCsv(nativeList,sizeof(nativeList),tag["uid"].as<const char*>()))return Invalid;
    ++nativeCount;
  }
  char card[320],rfid[320];
  if(!readExtraUid(verify["extra"],"card_uids",card,sizeof(card)) ||
     !readExtraUid(verify["extra"],"rfid_tag",rfid,sizeof(rfid)))return Invalid;
  if(!uidListEquals(nativeList,list) || !uidListEquals(card,list) || !uidListEquals(rfid,list))return Rejected;
  unsigned expectedCount=1;for(const char* p=list;*p;++p)if(*p==',')++expectedCount;
  if(nativeCount!=expectedCount)return Rejected;
  if(normalized) {
    Spool verified;const int check=spoolFindUid(c,normalized,verified,timeout);
    return check==Ok && verified.id==spoolId?Ok:check==Ok?Rejected:check;
  }
  return Ok;
}
int spoolLinkUid(const Config& c,int spoolId,const char* uid,uint32_t timeout) {
  if(spoolId<=0 || !uid || !*uid)return Invalid;
  char normalized[21];
  if(!normalizeUid(uid,uid+strlen(uid),normalized) ||
     (strlen(normalized)!=8 && strlen(normalized)!=14 && strlen(normalized)!=20))return Invalid;
  Spool owner;const int lookup=spoolFindUid(c,normalized,owner,timeout);
  if(lookup==Ok && owner.id!=spoolId)return Rejected;
  if(lookup!=Ok && lookup!=UidNotFound)return lookup;
  return syncSpoolUidSet(c,spoolId,normalized,timeout);
}
int spoolSyncUidFields(const Config& c,int spoolId,uint32_t timeout) {
  return syncSpoolUidSet(c,spoolId,nullptr,timeout);
}

int spoolMoveUid(const Config& c,int targetSpoolId,const char* uid,Spool* previousOwner,uint32_t timeout) {
  if(targetSpoolId<=0||!uid||!*uid)return Invalid;char normalized[21];
  if(!normalizeUid(uid,uid+strlen(uid),normalized)||(strlen(normalized)!=8&&strlen(normalized)!=14&&strlen(normalized)!=20))return Invalid;
  Spool owner;const int found=spoolFindUid(c,normalized,owner,timeout);
  if(found==UidNotFound)return spoolLinkUid(c,targetSpoolId,normalized,timeout);
  if(found!=Ok)return found;if(previousOwner)*previousOwner=owner;
  if(owner.id==targetSpoolId)return spoolLinkUid(c,targetSpoolId,normalized,timeout);
  const String root=baseUrl(c.spoolmanUrl);if(!validUrl(root))return Invalid;
  JsonDocument filter,doc;JsonObject f=filter.to<JsonObject>();f["id"]=true;f["archived"]=true;f["tags"][0]["uid"]=true;f["extra"]["card_uids"]=true;f["extra"]["rfid_tag"]=true;
  int code=getJson(root+"/api/v1/spool/"+owner.id,doc,timeout,&filter);if(code!=Ok)return code;
  if((doc["id"]|0)!=owner.id||(doc["archived"]|false))return Unavailable;
  bool removedAny=false;JsonVariantConst tags=doc["tags"];if(!tags.isNull()&&!tags.is<JsonArrayConst>())return Invalid;
  if(tags.is<JsonArrayConst>())for(JsonVariantConst tag:tags.as<JsonArrayConst>()) {
    const char* raw=tag["uid"]|"";char existing[21];if(!normalizeUid(raw,raw+strlen(raw),existing))return Invalid;
    if(!strcmp(existing,normalized)){code=deleteNativeUid(root,owner.id,raw,timeout);if(code!=Ok)return code;removedAny=true;}
  }
  for(const char* key:{"card_uids","rfid_tag"}) {
    char source[320],remaining[320];if(!readExtraUid(doc["extra"],key,source,sizeof(source)))return Invalid;
    bool contains=false,valid=true;contains=uidListHas(source,normalized,valid);if(!valid)return Invalid;
    if(contains){if(!removeUidCsv(source,normalized,remaining,sizeof(remaining)))return Invalid;code=patchUidField(root,owner.id,key,remaining,timeout);if(code!=Ok)return code;removedAny=true;}
  }
  if(!removedAny)return UidNotFound;
  Spool verify;code=spoolFindUid(c,normalized,verify,timeout);
  if(code==Ok)return Rejected;if(code!=UidNotFound)return code;
  return spoolLinkUid(c,targetSpoolId,normalized,timeout);
}

int spoolClearTags(const Config& c,int spoolId,uint32_t timeout) {
  if(spoolId<=0)return Invalid;const String root=baseUrl(c.spoolmanUrl);if(!validUrl(root))return Invalid;
  JsonDocument filter,doc;JsonObject f=filter.to<JsonObject>();f["id"]=true;f["archived"]=true;f["tags"][0]["uid"]=true;
  f["extra"]["card_uids"]=true;f["extra"]["rfid_tag"]=true;
  int code=getJson(root+"/api/v1/spool/"+spoolId,doc,timeout,&filter);if(code!=Ok)return code;
  if((doc["id"]|0)!=spoolId || (doc["archived"]|false))return Unavailable;
  JsonVariantConst tags=doc["tags"];if(!tags.isNull()&&!tags.is<JsonArrayConst>())return Invalid;
  // Delete native tag relations first. UID bytes are percent-encoded because
  // Spoolman accepts arbitrary tag identifiers, not only hexadecimal strings.
  if(tags.is<JsonArrayConst>())for(JsonVariantConst tag:tags.as<JsonArrayConst>()) {
    const char* uid=tag["uid"]|"";if(!*uid)return Invalid;String encoded;const char* hex="0123456789ABCDEF";
    for(const uint8_t* p=reinterpret_cast<const uint8_t*>(uid);*p;++p){uint8_t c=*p;if(isalnum(c)||c=='-'||c=='_'||c=='.'||c=='~')encoded+=char(c);else{encoded+='%';encoded+=hex[c>>4];encoded+=hex[c&15];}}
    WiFiClient client;HTTPClient http;if(!http.begin(client,root+"/api/v1/spool/"+spoolId+"/tag/"+encoded))return Transport;
    http.setConnectTimeout(timeout);http.setTimeout(timeout);const int response=http.sendRequest("DELETE");http.end();
    if(response<200||response>=300)return response>0?response:Transport;
  }
  code=patchUidField(root,spoolId,"card_uids","",timeout);if(code!=Ok)return code;
  code=patchUidField(root,spoolId,"rfid_tag","",timeout);if(code!=Ok)return code;
  JsonDocument verify;code=getJson(root+"/api/v1/spool/"+spoolId,verify,timeout,&filter);if(code!=Ok)return code;
  if(verify["tags"].is<JsonArrayConst>()&&verify["tags"].as<JsonArrayConst>().size())return Rejected;
  char card[320],rfid[320];if(!readExtraUid(verify["extra"],"card_uids",card,sizeof(card))||!readExtraUid(verify["extra"],"rfid_tag",rfid,sizeof(rfid)))return Invalid;
  return card[0]||rfid[0]?Rejected:Ok;
}

int u1State(const Config& c,State& out,uint32_t timeout) {
  out=State{}; JsonDocument doc; int code=stateDoc(printerBase(c),doc,timeout); if(code!=Ok)return code;
  auto s=doc["result"]["status"]; strlcpy(out.printState,s["print_stats"]["state"]|"",sizeof(out.printState));
  for(int i=0;i<4;i++){ auto conf=s["print_task_config"]; auto raw=s["filament_detect"]["info"][i]; Head& h=out.heads[i];
    h.loaded=conf["filament_exist"][i]|false; h.spoolId=conf["filament_spool_id"][i]|0;
    strlcpy(h.vendor,conf["filament_vendor"][i]|(raw["VENDOR"]|""),sizeof(h.vendor));
    strlcpy(h.material,conf["filament_type"][i]|(raw["MAIN_TYPE"]|""),sizeof(h.material));
    strlcpy(h.variant,conf["filament_sub_type"][i]|(raw["SUB_TYPE"]|""),sizeof(h.variant));
    strlcpy(h.color,conf["filament_color_rgba"][i]|"",sizeof(h.color)); }
  return Ok;
}
int assignSpool(const Config& c,int id,uint8_t head,uint32_t& confirmation,uint32_t timeout) {
  Spool spool; int code=spoolGet(c,id,spool,timeout); if(code!=Ok)return code;
  String base=printerBase(c), sm=baseUrl(c.spoolmanUrl); if(!validUrl(sm) || !base.length())return Invalid;
  if(!sameServer(base,sm,timeout))return InventoryMismatch;
  code=checkTarget(base,head,String(id),confirmation,timeout); if(code!=Ok)return code;
  JsonDocument payload; payload["script"]=String("SET_SPOOL_ID LANE=E")+head+" SPOOL_ID="+id;
  code=postJson(base+"/printer/gcode/script",payload,timeout,true); if(code!=Ok)return code;
  for(int attempt=0;attempt<10;++attempt){if(attempt)delay(500);State state; if(u1State(c,state,900)!=Ok)return ReadbackFailed;
    if(state.heads[head].spoolId==id && state.heads[head].material[0] && strcasecmp(state.heads[head].material,"NONE"))return Ok;}
  return ReadbackFailed;
}
int sendTag(const Config& c,const TagRecord& tag,const uint8_t* uid,uint8_t uidLen,uint8_t head,uint32_t& confirmation,uint32_t timeout) {
  if(head>=4 || !tag.brand[0] || !tag.material[0] || (uidLen!=0 && uidLen!=4 && uidLen!=7 && uidLen!=10) || (uidLen && !uid))return Invalid;
  long alpha,nozzleMin,nozzleMax,bedMin,bedMax;
  if(!parseOptionalInt(tag.alpha,255,alpha) || !parseOptionalInt(tag.minTemp,400,nozzleMin) ||
     !parseOptionalInt(tag.maxTemp,400,nozzleMax) || !parseOptionalInt(tag.bedMinTemp,130,bedMin) ||
     !parseOptionalInt(tag.bedMaxTemp,130,bedMax))return Invalid;
  if(nozzleMin<0 && tag.qidiNozzleMin)nozzleMin=tag.qidiNozzleMin;
  if(nozzleMax<0 && tag.qidiNozzleMax)nozzleMax=tag.qidiNozzleMax;
  if(nozzleMin>400 || nozzleMax>400 || (nozzleMin>=0 && nozzleMax>=0 && nozzleMin>nozzleMax) ||
     (bedMin>=0 && bedMax>=0 && bedMin>bedMax))return Invalid;
  unsigned long rgb=0;
  if(tag.colorHex[0]) {
    size_t n=strlen(tag.colorHex);
    if(tag.colorHex[0]!='#' || (n!=7 && n!=9))return Invalid;
    for(size_t i=1;i<n;i++)if(!isxdigit((unsigned char)tag.colorHex[i]))return Invalid;
    rgb=strtoul(tag.colorHex+1,nullptr,16); if(n==9)rgb>>=8;
  }
  String base=printerBase(c); if(!base.length())return Invalid;
  JsonDocument d; d["channel"]=head; JsonObject info=d["info"].to<JsonObject>();
  info["VENDOR"]=tag.brand; info["MAIN_TYPE"]=tag.material; if(tag.subtype[0])info["SUB_TYPE"]=tag.subtype;
  if(tag.colorHex[0])info["RGB_1"]=rgb;
  if(alpha>=0)info["ALPHA"]=alpha;
  if(nozzleMin>=0)info["HOTEND_MIN_TEMP"]=nozzleMin;
  if(nozzleMax>=0)info["HOTEND_MAX_TEMP"]=nozzleMax;
  if(bedMin>=0)info["BED_TEMP"]=bedMin;
  if(uidLen){JsonArray a=info["CARD_UID"].to<JsonArray>();for(uint8_t i=0;i<uidLen;i++)a.add(uid[i]);}
  // The confirmation is tied to exactly the JSON that will be transmitted.
  String target; serializeJson(d,target);
  int code=checkTarget(base,head,target,confirmation,timeout,true); if(code!=Ok)return code;
  // Ok means the printer accepted the request; it is not readback verification.
  return postJson(base+"/printer/filament_detect/set",d,timeout,false);
}
} }
