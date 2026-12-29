#pragma once
#include <Arduino.h>
#include <ArduinoJson.h>
#include "../model/tag_record.h"

// Run network operations on a worker, never in the LVGL or web callback.
namespace boxrfid { namespace integration {
struct Config {
  String spoolmanUrl;
  String u1Host;
  uint16_t u1Port = 7125;
  bool u1Enabled = true;
  bool spoolmanEnabled = true;
};
enum Result : int { Ok=200, Transport=-1, Invalid=-2, Unavailable=-3,
  Printing=-4, SensorUnknown=-5, ConfirmRequired=-6, Rejected=-7,
  ReadbackFailed=-8, InventoryMismatch=-9, UidNotFound=-12, UidAmbiguous=-13 };
struct Spool { int id=0; char vendor[48]={}, material[48]={}, name[48]={}, variant[48]={}, color[10]={}, tagUids[160]={}; float remaining=-1; bool hasTags=false; };
struct Head { bool loaded=false; int spoolId=0; char vendor[48]={}, material[48]={}, variant[48]={}, color[10]={}; };
struct State { char printState[24]={}; Head heads[4]; };
enum class BrowseKind : uint8_t { Vendors, Materials, Spools };
struct BrowsePage { Spool items[6]; uint8_t count=0; bool hasNext=false; };
// page is zero-based; vendors/materials are unique, sorted names from live,
// non-archived spools. Spools gives individual entries with IDs and weights.
int spoolBrowse(const Config&, BrowseKind, const char* vendor, const char* material,
                unsigned page, BrowsePage&, uint32_t timeout=6000, bool unlinkedOnly=false);
struct QidiIndices { uint8_t manufacturer=0, material=0, color=0; };
// Returns Invalid without modifying outputs when a required value cannot be
// represented exactly or when a catalog contains ambiguous matches.
int spoolToTag(const Spool&, TagFormat, OpenSpoolTier, TagRecord&, QidiIndices&);
int spoolHealth(const Config&, uint32_t timeout=4000);
int spoolPage(const Config&, unsigned offset, Spool* out, unsigned capacity, unsigned& count, uint32_t timeout=6000, bool unlinkedOnly=false, bool* pageDone=nullptr);
int spoolGet(const Config&, int id, Spool& out, uint32_t timeout=5000);
// Looks for a single UID across active Spoolman spools, including native tags
// and legacy fields. A miss is returned only after all pages were read.
int spoolFindUid(const Config&, const char* uid, Spool& out, uint32_t timeout=6000);
// Links a scanned UID to Spoolman's native tags and mirrors the complete UID
// list to card_uids and rfid_tag. Existing owners are checked first.
int spoolLinkUid(const Config&, int spoolId, const char* uid, uint32_t timeout=6000);
int spoolMoveUid(const Config&, int targetSpoolId, const char* uid, Spool* previousOwner=nullptr, uint32_t timeout=6000);
int spoolSyncUidFields(const Config&, int spoolId, uint32_t timeout=6000);
int spoolClearTags(const Config&, int spoolId, uint32_t timeout=6000);
int u1State(const Config&, State& out, uint32_t timeout=5000);
// confirmation is an opaque single-use value bound to the target and current
// printer record. For ConfirmRequired repeat with the returned value.
int assignSpool(const Config&, int spoolId, uint8_t head, uint32_t& confirmation, uint32_t timeout=5000);
int sendTag(const Config&, const TagRecord&, const uint8_t* uid, uint8_t uidLen, uint8_t head,
            uint32_t& confirmation, uint32_t timeout=5000);
} }
