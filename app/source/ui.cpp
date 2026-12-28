// Only the rows on screen exist in the document, so big libraries cost the same as small ones.
#include "ui.h"
#include "session.h"
#include "settings.h"
#include <RmlUi/Core.h>
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <map>
#include <memory>
#include <string>
#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <vector>
#include "i18n.h"
#include "modules.h"
#include "profiles.h"
#include "qr.h"
#include "render.h"
#include "rml_cpu.h"
#include "store.h"
#include "update.h"
#ifdef __SWITCH__
#include <switch.h>
#endif

namespace {

// For when neither the SD nor romfs has a theme.
const char kFallbackRml[] = R"RML(<rml><head><style>
body, div { display: block; }
span { display: inline; }
body { font-family: sg; font-size: 20px; color: #ffffff; background-color: #2d2d2d; width: 1280px; height: 720px; }
#bg { position: absolute; left: 0; top: 0; width: 1280px; height: 720px; }
#bg img { width: 1280px; height: 720px; }
#top { position: absolute; left: 40px; top: 20px; width: 1200px; height: 40px; white-space: nowrap; }
#top div { display: inline-block; margin-right: 30px; }
.screen { position: absolute; left: 40px; top: 90px; width: 1200px; height: 550px; display: none; }
.screen.show { display: block; }
.log { font-size: 14px; color: #9a9a9a; white-space: pre; }
.dot { display: inline-block; width: 14px; height: 14px; margin-right: 10px; background-color: #555555; }
.dot.on { background-color: #00c3e3; }
#qr-box { position: absolute; left: 0; top: 0; width: 476px; height: 476px; background-color: #ffffff; text-align: center; }
#qr-box img { margin-top: 10px; }
#login-text { position: absolute; left: 520px; top: 0; width: 680px; }
#grid { width: 1152px; height: 520px; }
.card { float: left; position: relative; width: 160px; height: 240px; margin-right: 32px; margin-bottom: 26px; background-color: #3c3c3c; }
.card img { width: 160px; height: 240px; }
.ph { width: 140px; height: 220px; padding: 10px; overflow: hidden; }
.ph-id { position: absolute; left: 8px; bottom: 8px; font-size: 14px; }
.badge { position: absolute; left: 6px; top: 6px; background-color: #1fd17a; color: #10241a; font-size: 13px; }
.ring { position: absolute; left: -8px; top: -8px; width: 168px; height: 248px; border: 4px #00c3e3; display: none; }
.card.sel .ring { display: block; }
#empty { display: none; }
#empty.show { display: block; }
#sel-line { position: absolute; left: 0; top: 520px; width: 1200px; }
#d-cover { position: absolute; left: 0; top: 0; width: 300px; height: 450px; background-color: #3c3c3c; }
#d-cover img { width: 300px; height: 450px; }
#d-info { position: absolute; left: 340px; top: 0; width: 860px; }
.pill { display: inline-block; margin-right: 14px; }
#progress { display: none; }
#progress.show { display: block; }
#bar { width: 760px; height: 16px; background-color: #4a4a4a; }
#bar-fill { height: 16px; background-color: #00c3e3; }
#set-path { height: 20px; font-size: 16px; color: #9a9a9a; }
#set-title { font-size: 26px; }
#set-profile { position: absolute; right: 200px; top: 20px; display: none; }
#set-profile.show { display: block; }
#set-rows { width: 1000px; margin-top: 12px; }
.set-row { height: 40px; line-height: 40px; padding-left: 16px; background-color: #3c3c3c; margin-bottom: 6px; }
.set-row.off { color: #8a8a8a; }
.set-row.sel { background-color: #00c3e3; color: #2d2d2d; }
.set-row.confirm { background-color: #ffd36b; color: #2d2d2d; }
#set-more { height: 22px; color: #9a9a9a; }
.set-label { display: inline-block; width: 560px; }
#set-desc { width: 1000px; margin-top: 8px; font-size: 18px; }
#set-meta { margin-top: 8px; font-size: 15px; color: #bdbdbd; }
.set-warn { color: #ffd36b; }
.chg { font-weight: bold; }
#toasts { position: absolute; right: 40px; top: 6px; width: 760px; z-index: 10; }
.toast { height: 34px; line-height: 34px; margin-bottom: 6px; padding: 0px 16px; font-size: 16px; white-space: nowrap;
         overflow: hidden; text-overflow: ellipsis; background-color: #1f4f5a; color: #d8f6ff; }
.toast.error { background-color: #6a2626; color: #ffe0e0; }
#top.toasting #net, #top.toasting #sd, #top.toasting #clock { display: none; }
#ach-clip { position: absolute; left: 0; top: 80px; width: 1200px; height: 426px; overflow: hidden; clip: always; }
#ach-rows { position: absolute; left: 0; top: 0; width: 1200px; }
.ach-row { position: relative; height: 66px; margin-bottom: 6px; background-color: #3c3c3c; }
.ach-row.head { background-color: transparent; line-height: 66px; }
.ach-row.sel { background-color: #00c3e3; color: #2d2d2d; }
.ach-row.locked { color: #9a9a9a; }
.ach-icon { position: absolute; left: 5px; top: 5px; width: 56px; height: 56px; }
.ach-row.locked .ach-icon img { image-color: #5a5a5a; }
.ach-name { position: absolute; left: 76px; top: 4px; width: 900px; height: 24px; overflow: hidden; }
.ach-desc { position: absolute; left: 76px; top: 28px; width: 900px; height: 36px; font-size: 14px; overflow: hidden; }
.ach-date { position: absolute; right: 16px; top: 4px; font-size: 14px; }
#ach-more { position: absolute; left: 0; top: 510px; font-size: 14px; }
#acct { position: absolute; left: 40px; top: 80px; width: 420px; padding: 12px; background-color: #262626; z-index: 6; display: none; }
#acct.show { display: block; }
#acct-avatar img { width: 72px; height: 72px; }
.acct-row { height: 40px; line-height: 40px; padding-left: 12px; }
.acct-row.sel { background-color: #00c3e3; color: #2d2d2d; }
#avatar img { width: 44px; height: 44px; }
#hints { position: absolute; left: 40px; top: 670px; white-space: nowrap; }
.hint, .btn { display: inline-block; margin-right: 12px; }
</style></head><body>
<div id="bg"></div>
<div id="top"><div id="avatar"></div><div id="user"></div><div id="net"></div><div id="sd"></div><div id="clock"></div></div>
<div id="scr-busy" class="screen"><div id="busy-title"></div>
 <div><div id="dot0" class="dot"></div><div id="dot1" class="dot"></div><div id="dot2" class="dot"></div></div>
 <div id="busy-log" class="log"></div></div>
<div id="scr-login" class="screen"><div id="qr-box" data-size="456"></div><div id="login-text">
 <div data-i18n="login.fallback"></div>
 <div id="qr-url"></div><div id="login-msg"></div></div></div>
<div id="scr-library" class="screen"><div id="grid" data-cols="6" data-rows="2"></div>
 <div id="empty"></div>
 <div id="sel-line"><span id="sel-name"></span> <span id="sel-meta"></span> <span id="sel-count"></span></div></div>
<div id="scr-detail" class="screen"><div id="d-cover"></div><div id="d-info"><div id="d-name"></div><div id="d-meta"></div>
 <div id="d-state"></div><div id="progress"><div id="bar"><div id="bar-fill"></div></div><div id="p-text"></div></div></div></div>
<div id="scr-settings" class="screen"><div id="set-path"></div><div id="set-title"></div><div id="set-profile"></div>
 <div id="set-rows" data-rows="6"></div><div id="set-more"></div><div id="set-desc"></div><div id="set-meta"></div></div>
<div id="scr-ach" class="screen"><div id="ach-path"></div><div id="ach-title" data-i18n="ach.title"></div><div id="ach-count"></div>
 <div id="ach-msg"></div><div id="ach-clip"><div id="ach-rows" data-rows="6"></div></div><div id="ach-more"></div></div>
<div id="scr-error" class="screen"><div data-i18n="error.title"></div><div id="err-msg"></div><div id="err-log" class="log"></div></div>
<div id="acct"><div id="acct-head"><div id="acct-avatar"></div><div id="acct-name"></div><div id="acct-sub"></div></div>
 <div id="acct-rows"></div></div>
<div id="hints"></div>
<div id="toasts" data-max="2"></div>
<div id="start"><div data-i18n="launch.starting"></div><div id="start-name"></div></div>
</body></rml>)RML";

enum class Upd { Off, Checking, Ask, Working, Failed, Plugin, Saving, Module };
enum class Screen { None, Busy, Login, Library, Detail, Settings, Error, Ach };

struct AchIconEntry {
  AchIconState state = AchIconState::Failed;
  Pixels px;
  uint64_t used = 0;
  double failed_at = 0;
};
constexpr size_t kMaxAchIcons = 64;

struct CoverEntry {
  CoverState state = CoverState::Failed;
  Pixels grid, big;
  uint64_t used = 0;
  double failed_at = 0;    // retried a minute later
};

constexpr size_t kMaxCovers = 72;   // about 0.7 MB each

void (*g_log)(const char*) = nullptr;
UiRenderer* g_renderer = nullptr;
CpuSystemInterface g_system;
Rml::Context* g_ctx = nullptr;
Rml::ElementDocument* g_doc = nullptr;
bool g_ready = false;
#ifdef __SWITCH__
bool g_pl_open = false;
#endif

constexpr double kTransitionS = 0.20;
constexpr double kPageTransitionS = 0.16;
// Disabled: the game's picture also runs behind the status bar, which doesn't slide, so it looked torn.
constexpr int kSlidePx = 0;

struct TransitionState {
  bool pending = false;
  bool active = false;
  double start = 0, dur = kTransitionS;
  int dir = 0;            // 1 deeper, -1 back, 0 cross-fade
  int from = 0, to = 0, frames = 0;
  double asked = 0, last = 0, worst_gap = 0, worst_update = 0;
};
TransitionState g_tr;
double g_update_s = 0;

struct Scroller {
  double pos = 0;
  double vel = 0;           // rows per second
  bool drag = false;
  bool moving = false;
  bool snap = true;
  double last_t = 0;

  static constexpr double kEaseS = 0.055;
  static constexpr double kFrictionS = 0.325;
  static constexpr double kMinFlick = 1.5;     // rows per second

  bool coasting() const { return drag || vel != 0; }
  void stop() {
    vel = 0;
    drag = false;
  }
  // While coasting, target follows the list. True while it still moves.
  bool step(int& target, int max_top, double now) {
    const double dt = moving ? std::clamp(now - last_t, 0.0, 0.1) : 1.0 / 60.0;
    last_t = now;
    target = std::clamp(target, 0, std::max(0, max_top));
    if (snap || max_top <= 0) {
      pos = target;
      vel = 0;
      snap = false;
      return moving = false;
    }
    if (drag) {
      pos = std::clamp(pos, 0.0, double(max_top));
      target = std::clamp(int(std::lround(pos)), 0, max_top);
      return moving = false;
    }
    if (vel != 0) {
      pos += vel * dt;
      vel *= std::exp(-dt / kFrictionS);
      if (pos <= 0 || pos >= max_top || std::fabs(vel) < kMinFlick) vel = 0;
      pos = std::clamp(pos, 0.0, double(max_top));
      target = std::clamp(int(std::lround(pos)), 0, max_top);
      return moving = true;
    }
    const double d = target - pos;
    if (std::fabs(d) < 0.002) {
      pos = target;
      return moving = false;
    }
    pos += d * (1.0 - std::exp(-dt / kEaseS));
    return moving = true;
  }
  void settle(int target) {
    pos = target;
    vel = 0;
    drag = moving = false;
  }
};

struct View {
  int seen_gen = -1, seen_apps_gen = -1;
  Phase phase = Phase::Connecting;
  std::string message, qr_url, account, install_name;
  uint32_t install_appid = 0;
  bool cancelling = false;
  bool offline = false;
  std::vector<std::string> log_tail;
  std::vector<AppEntry> all;
  std::string pc_name;
  std::map<uint32_t, PcGame> pc_games;
  int seen_pc_gen = -1;
  std::vector<std::string> exes;
  std::string exe_default;
  uint32_t exe_for = 0;
  bool exe_failed = false;
  int seen_exe_gen = -1;
  std::vector<AppEntry> apps;

  int group = 0;
  std::string group_name = "installed";
  std::string order;   // empty: not read yet
  std::map<uint32_t, StoreInfo> store;
  std::vector<UserCollection> collections;
  int seen_collections_gen = -1;
  // OR within a section, AND across sections.
  std::vector<std::string> filters{"type:game"};
  bool filter_open = false;
  int filter_sel = 0, filter_top = 0;
  int filter_shown = 9;
  uint32_t starting = 0;
  bool launch_pc = false;
  uint32_t launch_req = 0;
  bool restart_req = false;
  bool plugin_starting = false;
  uint32_t leaving = 0;
  bool leaving_hidden = false;
  int update_gen = -1, module_gen = -1;
  Upd upd = Upd::Off;
  double upd_t = 0;
  uint32_t confirm_delete = 0;
  bool deleting = false;
  bool pc_ip_req = false;
  std::string search;
  bool search_req = false;
  bool args_req = false;
  uint32_t set_appid = 0;
  uint32_t args_appid = 0;
  std::vector<uint32_t> queue, interrupted;
  int seen_queue_gen = -1;
  int pct = -1;                 // -1 = size not known yet
  Screen screen = Screen::None;
  int sel = 0, top_row = 0, cols = 6, rows = 2;
  uint32_t sel_appid = 0;
  bool detail = false;
  uint32_t detail_appid = 0;
  // Rows index ach.items, -1 and -2 are the section titles.
  bool ach_open = false, ach_loading = false;
  AchList ach;
  std::vector<int> ach_rows;
  int ach_sel = 0, ach_top = 0, ach_shown = 6;
  std::map<std::string, AchIconEntry> ach_icons;
  std::vector<std::string> ach_want_published;
  std::string ach_sig;
  int ach_shown_sel = -1;
  bool settings = false;
  int set_page = 0;
  bool set_confirm = false;
  int set_sel = 0, set_top = 0;
  std::string pending_log;       // ui_input holds sh.mu and can't log
  int set_shown = 6;
  Scroller lib_sc, set_sc, ach_sc;
  bool lib_smooth = false, set_smooth = false, ach_smooth = false;
  int lib_view = 0, lib_built = 2, lib_off = 0;
  int set_view = 0, set_built = 6, set_off = 0;
  int ach_view = 0, ach_built = 6, ach_off = 0;
  bool moving = false;
  int screen_key = -1;
  uint64_t frames = 0;
  bool dirty = true;
  std::string grid_sig;
  int shown_sel = -1;
  std::map<std::string, std::string> texts;

  std::map<uint32_t, CoverEntry> covers;
  uint64_t use_clock = 0;
  std::vector<uint32_t> want_published;

  uint32_t hero_appid = 0;
  Pixels hero;
  int hero_serial = 0;

  QrCode qr;
  std::string qr_text;
  int qr_serial = 0;

  std::string persona;
  std::vector<std::string> saved_accounts;
  Pixels avatar_small, avatar_big;
  int avatar_serial = 0, seen_avatar_gen = -1, seen_session_gen = -1;
  std::vector<SaveConflict> saves;
  uint32_t save_shown = 0;
  int save_sel = 2;             // starts on "later", so a stray A chooses nothing
  double save_t = 0;            // ignores buttons meant for the previous screen
  uint32_t save_play = 0;
  bool play_unsynced = false;
  bool acct_open = false;
  int acct_page = 0, acct_sel = 0;
  bool acct_confirm = false;
  bool switching = false;

  double speed_t = 0, speed = 0;
  double prog_t = 0;   // throttled, drawing shares the CPU with the install
  uint64_t speed_bytes = 0;
  std::string clock;
};
View V;
int g_lang_gen = -1;   // -1 for a new document


// One "<appid> <arguments>" per line, appid 0 for every game.
constexpr const char* kArgsFile = SG_DIR "/launch_args.txt";
constexpr const char* kExeFile = SG_DIR "/launch_exe.txt";
constexpr size_t kArgsMax = 200;   // must fit in hbloader's command line with the path
struct AppLines {
  const char* path;
  size_t max;
  std::map<uint32_t, std::string> v;
  bool loaded = false, saved = true;
  const std::string& get(uint32_t appid);
  void set(uint32_t appid, std::string text);
};
// Modules whose signatures were already looked for in the game, so a new one in the list is still offered.
AppLines g_args{kArgsFile, kArgsMax, {}}, g_exe{kExeFile, 400, {}}, g_scanned{SG_DIR "/launch_modules.txt", 400, {}};

const std::string& AppLines::get(uint32_t appid) {
  if (!loaded) {
    loaded = true;
    if (FILE* f = std::fopen(path, "r")) {
      char line[512];
      while (std::fgets(line, sizeof line, f)) {
        char* end = nullptr;
        unsigned long a = std::strtoul(line, &end, 10);
        if (end == line || *end != ' ') continue;
        std::string t(end + 1);
        while (!t.empty() && (t.back() == '\n' || t.back() == '\r' || t.back() == ' ')) t.pop_back();
        if (!t.empty() && t.size() <= max) v[uint32_t(a)] = t;
      }
      std::fclose(f);
    }
  }
  static const std::string none;
  auto it = v.find(appid);
  return it == v.end() ? none : it->second;
}

void AppLines::set(uint32_t appid, std::string t) {
  get(appid);   // load first to keep the other games' lines
  for (char& c : t)
    if (c == '\n' || c == '\r' || c == '\t') c = ' ';
  while (!t.empty() && t.back() == ' ') t.pop_back();
  while (!t.empty() && t.front() == ' ') t.erase(t.begin());
  if (t.size() > max) t.resize(max);
  if (t.empty()) v.erase(appid); else v[appid] = t;
  mkdir(SG_DIR, 0777);
  std::string tmp = std::string(path) + ".tmp";
  bool ok = false;
  if (FILE* f = std::fopen(tmp.c_str(), "w")) {
    ok = true;
    for (auto& [a, x] : v) ok &= std::fprintf(f, "%u %s\n", a, x.c_str()) > 0;
    ok &= std::fclose(f) == 0;
    if (ok) { std::remove(path); ok = std::rename(tmp.c_str(), path) == 0; }
    if (!ok) std::remove(tmp.c_str());
  }
  saved = ok;
}
const std::string& args_of(uint32_t appid) { return g_args.get(appid); }
const std::string& exe_of(uint32_t appid) { return g_exe.get(appid); }

std::string args_short(const std::string& a, size_t n) { return a.size() > n ? a.substr(0, n - 3) + "..." : a; }
// Paths keep their end.
std::string path_short(const std::string& a, size_t n) {
  if (a.size() <= n) return a;
  size_t i = a.size() - (n - 3);
  while (i < a.size() && (uint8_t(a[i]) & 0xc0) == 0x80) i++;   // not inside a UTF-8 character
  return "..." + a.substr(i);
}
bool same_path(const std::string& a, const std::string& b) {   // Windows paths ignore case
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](unsigned char x, unsigned char y) { return std::tolower(x) == std::tolower(y); });
}

// Keep in sync with wine/horizon/src/horizon_accel.c, which reads these files. Options that need memory
// faults are left out on purpose.
struct OptValue { const char* v; const char* label; };
struct FexOpt {
  const char* key;
  std::vector<OptValue> values;
  const char* preset[4];   // safe, fast, fastest, unsafe
  bool needs_tso;
  bool in_preset = true;   // false: kept when the profile changes
  const char* prefix = "fex.";
  bool names_preset = true;   // in_preset only. false: changing it doesn't make the profile "custom", and profiles leave it alone
};
const std::vector<OptValue> kOnOff = {{"1", "val.on"}, {"0", "val.off"}};
enum { kOptTSO, kOptVectorTSO, kOptMemcpyTSO, kOptVolatile, kOptX87, kOptMultiblock, kOptMaxInst,
       kOptSMC, kOptL2, kOptL1, kOptABIFlags, kOptHud, kOptCompilers, kOptGpuMem,
       kOptLazyReserve, kOptExtReserve, kOptPrograms, kOptVideoPool, kOptVideoSysmem, kOptCallRet, kOptKernelStack, kOptCorner, kOptParallelWake, kOptNullChecks, kOptResolution };
const std::vector<FexOpt> kFexOpts = {
    {"TSOEnabled", kOnOff, {"1", "1", "1", "0"}, false},
    {"VectorTSOEnabled", kOnOff, {"1", "0", "0", "0"}, true},
    {"MemcpySetTSOEnabled", kOnOff, {"1", "0", "0", "0"}, true},
    {"VolatileMetadata", kOnOff, {"1", "1", "1", "1"}, false},
    {"X87ReducedPrecision", kOnOff, {"0", "0", "1", "1"}, false},
    {"Multiblock", kOnOff, {"1", "1", "1", "1"}, false},
    {"MaxInst", {{"500", "500"}, {"1000", "1000"}, {"2000", "2000"}, {"5000", "5000"}, {"10000", "10000"}},
     {"5000", "5000", "5000", "5000"}, false},
    // On the "Compatibility" page, but the profiles set it too.
    {"SMCChecks",
     {{"wximage", "opt.SMCChecks.v.wximage"}, {"wxfull", "opt.SMCChecks.v.wxfull"}, {"full", "opt.SMCChecks.v.full"},
      {"none", "opt.SMCChecks.v.none"}},
     {"wxfull", "wximage", "wximage", "wximage"}, false},
    {"DisableL2Cache", {{"1", "val.off"}, {"0", "val.on"}}, {"1", "1", "1", "1"}, false},
    {"DynamicL1Cache", kOnOff, {"1", "1", "1", "1"}, false},
    {"ABILocalFlags", kOnOff, {"0", "1", "1", "1"}, false},
    {"hud", {{"off", "val.off"}, {"fps", "FPS"}, {"full", "opt.hud.v.full"}}, {"off", "off", "off", "off"}, false, false, "dxvk."},
    {"compilers", {{"1", "1"}, {"2", "2"}, {"3", "3"}, {"4", "4"}}, {"2", "2", "2", "2"}, false, false, "dxvk."},
    {"gpu_memory", {{"auto", "val.auto"}, {"1024", "1 GB"}, {"2048", "2 GB"}, {"3072", "3 GB"}, {"4096", "4 GB"}},
     {"2048", "2048", "2048", "2048"}, false, false, "dxvk."},
    {"lazy_reserve", kOnOff, {"1", "1", "1", "1"}, false, false, "mem."},
    {"extended_reserve", kOnOff, {"0", "0", "0", "0"}, false, false, "mem."},   // Unreal 5 needs 96 GB of address space
    {"parallel_programs", kOnOff, {"0", "0", "0", "0"}, false, false, "launch."},   // SG_PROCESSES in wine.nro
    {"video_pool", kOnOff, {"1", "1", "1", "1"}, false, false, "mem."},   // video frames from the game's pool, not Wine's 1 GB
    // Shared D3D11 textures don't work here, so the video goes through RAM.
    {"system_memory", kOnOff, {"1", "0", "0", "0"}, false, true, "video.", false},
    {"CallRetStackKB", {{"4096", "4 MB"}, {"2048", "2 MB"}, {"1024", "1 MB"}, {"512", "512 KB"}, {"256", "256 KB"}},
     {"4096", "2048", "2048", "2048"}, false, true, "fex.", false},
    {"kernel_stack_kb", {{"1024", "1 MB"}, {"512", "512 KB"}, {"256", "256 KB"}}, {"1024", "512", "512", "512"}, false, true,
     "mem.", false},
    {"corner", {{"tl", "opt.corner.v.tl"}, {"tr", "opt.corner.v.tr"}, {"bl", "opt.corner.v.bl"}, {"br", "opt.corner.v.br"}},
     {"br", "br", "br", "br"}, false, false, "overlay."},
    {"parallel_wake", kOnOff, {"0", "0", "1", "1"}, false, true, "sync.", false},
    {"GuestNullChecks", kOnOff, {"1", "1", "1", "0"}, false},
    {"resolution", {{"720", "720p"}, {"1080", "1080p"}}, {"720", "720", "720", "720"}, false, false, "video."},   // the screen the game sees
};
std::string opt_text(const FexOpt& o, const char* part) {
  return tr((std::string("opt.") + o.key + "." + part).c_str());
}
const char* value_label(const OptValue& v) {
  return std::strchr(v.label, '.') && !std::strchr(v.label, ' ') ? tr(v.label) : v.label;
}
struct FexCat { const char* id; std::vector<int> opts; };
const std::vector<FexCat> kFexCats = {
    {"tso", {kOptTSO, kOptVectorTSO, kOptMemcpyTSO, kOptVolatile}},
    {"x87", {kOptX87}},
    {"jit", {kOptMultiblock, kOptMaxInst, kOptABIFlags}},
    {"cache", {kOptL2, kOptL1}},
    {"dxvk", {kOptHud, kOptCompilers}},
};
std::string cat_name(int c) { return tr((std::string("cat.") + kFexCats[size_t(c)].id).c_str()); }
std::string cat_desc(int c) { return tr((std::string("cat.") + kFexCats[size_t(c)].id + ".desc").c_str()); }
// Shown after the lender's three rows.
const std::vector<int> kCompatOpts = {kOptResolution, kOptLazyReserve, kOptExtReserve, kOptPrograms, kOptVideoPool, kOptVideoSysmem, kOptCallRet, kOptKernelStack, kOptParallelWake, kOptSMC, kOptNullChecks, kOptGpuMem};
// legacy_lender is for old files without a "lender=" line.
struct FexPreset { const char* key; bool legacy_lender; };
constexpr FexPreset kPresets[] = {{"safe", false}, {"fast", true}, {"fastest", true}, {"unsafe", true}};
std::string preset_name(int p) { return tr((std::string("preset.") + kPresets[p].key).c_str()); }
std::string preset_desc(int p) { return tr((std::string("preset.") + kPresets[p].key + ".desc").c_str()); }
constexpr int kNumPresets = int(sizeof kPresets / sizeof kPresets[0]);
constexpr int kDefaultPreset = 1;
constexpr const char* kPresetFile = SG_DIR "/wine/fex-preset.txt";
int g_preset = kDefaultPreset;
bool g_custom = false;
std::vector<int> g_opt;
void toast_error(const std::string& msg);
void toast_info(const std::string& msg);
bool g_lender = true, g_set_loaded = false, g_set_saved = true;
uint32_t g_set_loaded_for = 0;
bool g_game_own = false;
using SettingLines = std::vector<std::pair<std::string, std::string>>;
SettingLines g_shared;   // of V.set_appid, read when its settings open so a new cache can't move the rows
std::vector<Module> g_offered;   // same
std::map<std::string, int> g_mod_have;   // installed versions, the pages ask every frame
std::vector<std::string> g_mods;   // turned on
// The middle is the safest, a game died with the lender taking from the top.
struct LenderPos { const char* key; const char* label; };
constexpr LenderPos kLenderPos[] = {{"start", "lender_pos.start"}, {"middle", "lender_pos.middle"}, {"end", "lender_pos.end"}};
constexpr int kNumLenderPos = int(sizeof kLenderPos / sizeof kLenderPos[0]);
constexpr int kDefaultLenderPos = 2;
int g_lender_pos = kDefaultLenderPos;
// If the game touches a lent page it dies, so lending less is safer.
constexpr int kLenderMaxStep = 128, kLenderMaxTop = 3072, kDefaultLenderMax = kLenderMaxTop;
int g_lender_max = kDefaultLenderMax;
std::string lender_max_label(int mb) {
  char b[32];
  if (mb % 1024) std::snprintf(b, sizeof b, "%d MB", mb);
  else std::snprintf(b, sizeof b, "%d GB", mb / 1024);
  return b;
}

bool g_offline_start = sg_offline_mode();
const int kRamWarnSteps[] = {0, 4, 6, 8};
constexpr int kRamWarnDefault = 4;
int g_ram_warn = -1;   // -1: not read yet
int ram_warn_gb() {
  if (g_ram_warn < 0) {
    g_ram_warn = kRamWarnDefault;
    const std::string v = setting("ram_warning");
        for (int k : kRamWarnSteps)
      if (v == std::to_string(k)) g_ram_warn = k;
  }
  return g_ram_warn;
}

enum class SetRow { Own, Profile, Modules, Module, Lender, LenderPos, LenderMax, Launch, Args, MainExe, Exe, Offline, CloudSync, SessionPlugin, RamWarn, Language, GameLanguage, Compat, Advanced,
                    Restore, Update, Category, Option };
struct SetRowRef { SetRow kind; int idx; };
constexpr int kPageMain = 0, kPageAdvanced = 1, kPageCompat = 2, kPageCat = 3;
constexpr int kPageLaunch = 100, kPageExe = 101, kPageModules = 102;
bool page_is_cat(int page) { return page >= kPageCat && page < kPageLaunch; }
constexpr bool kDefaultLender = true;   // it only lends once the console runs out of memory

std::string game_settings_path(uint32_t appid) { return SG_DIR "/wine/games/" + std::to_string(appid) + ".txt"; }
std::map<uint32_t, bool> g_own_cache;   // the detail page asks every frame
bool game_has_own(uint32_t appid) {
  auto it = g_own_cache.find(appid);
  if (it != g_own_cache.end()) return it->second;
  struct stat st;
  return g_own_cache[appid] = stat(game_settings_path(appid).c_str(), &st) == 0;
}

// Cached, the pages ask every frame.
bool g_lang_saved = true, g_game_lang_saved = true;
std::map<uint32_t, std::string> g_game_lang_cache, g_game_sup_cache;
const std::string& game_lang_forced(uint32_t appid) {
  auto it = g_game_lang_cache.find(appid);
  if (it != g_game_lang_cache.end()) return it->second;
  return g_game_lang_cache[appid] = i18n_game_forced(appid);
}
const std::string& game_lang_supported(uint32_t appid) {
  auto it = g_game_sup_cache.find(appid);
  if (it != g_game_sup_cache.end()) return it->second;
  return g_game_sup_cache[appid] = i18n_game_supported(appid);
}
std::string language_choice_label(int choice) {
  return choice < 0 ? trf("lang.auto", {i18n_system().native}) : std::string(i18n_languages()[size_t(choice)].native);
}

std::string esc(const std::string& s);
std::string update_mb(uint64_t b) {
  char t[32];
  std::snprintf(t, sizeof t, "%.1f", double(b) / (1024.0 * 1024.0));
  for (char* c = t; *c; c++)
    if (*c == '.') *c = i18n_decimal();
  return t;
}
std::string update_pct(const UpdateStatus& u) { return std::to_string(u.total ? int(u.done * 100 / u.total) : 0); }
std::string update_row_value() {
  const UpdateStatus u = update_status();
  switch (u.state) {
    case UpdateStatus::Checking: return tr("row.update.checking");
    case UpdateStatus::UpToDate: return trf("row.update.uptodate", {u.installed});
    case UpdateStatus::Available: return trf("row.update.available", {u.latest});
    case UpdateStatus::Working:
      return trf("row.update.working", {std::to_string(u.step), std::to_string(u.steps), update_pct(u)});
    case UpdateStatus::Done:
      return u.restart_needed ? std::string(tr("row.update.restart")) : trf("row.update.done", {u.installed});
    case UpdateStatus::Failed: return tr("row.update.failed");
    default: return u.restart_needed ? std::string(tr("row.update.restart")) : trf("row.update.idle", {u.installed});
  }
}
std::string update_row_meta() {
  const UpdateStatus u = update_status();
  std::string m;
  switch (u.state) {
    case UpdateStatus::Available:
      m = esc(trf("meta.update.available", {u.installed, u.latest}));
      if (!u.notes.empty()) m += "  ·  " + esc(u.notes);
      break;
    case UpdateStatus::Working: {
      const char* ph = u.phase == UpdateStatus::Download ? "meta.update.download"
                       : u.phase == UpdateStatus::Verify ? "meta.update.verify" : "meta.update.apply";
      m = esc(trf("meta.update.working", {u.step_version + (u.step_full ? std::string(" ") + tr("meta.update.full") : ""),
                                          trf(ph, {update_mb(u.done), update_mb(u.total)})}));
      break;
    }
    case UpdateStatus::Failed:
      m = "<span class=\"set-warn\">" + esc(trf(u.error_key.c_str(), {u.error_detail})) + "</span>  ·  " +
          esc(trf("meta.update.kept", {u.installed}));
      break;
    case UpdateStatus::Done:
    case UpdateStatus::UpToDate:
    case UpdateStatus::Idle:
      if (u.restart_needed) m = "<span class=\"set-warn\">" + esc(tr("meta.update.restart")) + "</span>";
      break;
    default: break;
  }
  return m;
}
const char* update_row_action() {
  const UpdateStatus u = update_status();
  if (update_running()) return nullptr;
  if (u.restart_needed && (u.state == UpdateStatus::Done || u.state == UpdateStatus::Idle)) return "hint.update.restart";
  if (u.state == UpdateStatus::Available) return "hint.update.apply";
  if (u.state == UpdateStatus::Failed) return "hint.retry";
  return "hint.update.check";
}

std::vector<SetRowRef> settings_rows(int page) {
  std::vector<SetRowRef> r;
  if (page == kPageMain) {
    if (V.set_appid) r.push_back({SetRow::Own, 0});
    r.push_back({SetRow::Profile, 0});
    r.push_back({V.set_appid ? SetRow::Launch : SetRow::Args, 0});
    if (V.set_appid && !g_offered.empty()) r.push_back({SetRow::Modules, 0});
    if (!V.set_appid) r.push_back({SetRow::Offline, 0});
    if (!V.set_appid) r.push_back({SetRow::CloudSync, 0});
    if (!V.set_appid && session_plugin_state() != SessionPlugin::Unavailable) r.push_back({SetRow::SessionPlugin, 0});
    if (!V.set_appid) r.push_back({SetRow::RamWarn, 0});
    r.push_back({V.set_appid ? SetRow::GameLanguage : SetRow::Language, 0});
    r.push_back({SetRow::Option, kOptCorner});
    r.push_back({SetRow::Compat, 0});
    r.push_back({SetRow::Advanced, 0});
    r.push_back({SetRow::Restore, 0});
    if (!V.set_appid) r.push_back({SetRow::Update, 0});
  } else if (page == kPageLaunch) {
    r.push_back({SetRow::Args, 0});
    r.push_back({SetRow::MainExe, 0});
  } else if (page == kPageModules) {
    for (size_t i = 0; i < g_offered.size(); ++i) r.push_back({SetRow::Module, int(i)});
  } else if (page == kPageExe) {
    r.push_back({SetRow::Exe, -1});
    if (V.exe_for == V.set_appid)
      for (size_t i = 0; i < V.exes.size(); ++i)
        if (!same_path(V.exes[i], V.exe_default)) r.push_back({SetRow::Exe, int(i)});
  } else if (page == kPageAdvanced) {
    for (int c = 0; c < int(kFexCats.size()); ++c) r.push_back({SetRow::Category, c});
  } else if (page == kPageCompat) {
    for (SetRow k : {SetRow::Lender, SetRow::LenderPos, SetRow::LenderMax}) r.push_back({k, 0});
    for (int o : kCompatOpts) r.push_back({SetRow::Option, o});
  } else {
    for (int o : kFexCats[size_t(page - kPageCat)].opts) r.push_back({SetRow::Option, o});
  }
  return r;
}

int main_row(SetRow kind) {
  const std::vector<SetRowRef> r = settings_rows(kPageMain);
  for (size_t i = 0; i < r.size(); ++i)
    if (r[i].kind == kind) return int(i);
  return 0;
}

int opt_index(const FexOpt& o, const std::string& v) {
  for (size_t i = 0; i < o.values.size(); ++i)
    if (v == o.values[i].v) return int(i);
  return -1;
}

int preset_value(size_t opt, int p) { return std::max(0, opt_index(kFexOpts[opt], kFexOpts[opt].preset[p])); }

int compat_default(size_t opt) { return preset_value(opt, kFexOpts[opt].in_preset ? g_preset : kDefaultPreset); }
bool is_compat(int opt) { return std::find(kCompatOpts.begin(), kCompatOpts.end(), opt) != kCompatOpts.end(); }
int row_default(int opt) { return is_compat(opt) ? compat_default(size_t(opt)) : preset_value(size_t(opt), kDefaultPreset); }

void apply_preset(int p) {
  int from = g_preset;
  g_preset = p;
  g_custom = false;
  if (g_opt.size() != kFexOpts.size()) {
    g_opt.assign(kFexOpts.size(), 0);
    for (size_t i = 0; i < kFexOpts.size(); ++i) g_opt[i] = preset_value(i, kDefaultPreset);
    from = kDefaultPreset;
  }
  for (size_t i = 0; i < kFexOpts.size(); ++i)
    if (kFexOpts[i].in_preset && (kFexOpts[i].names_preset || g_opt[i] == preset_value(i, from))) g_opt[i] = preset_value(i, p);
}

// -1 if none.
int matching_preset() {
  for (int p = 0; p < kNumPresets; ++p) {
    bool same = true;
    for (size_t i = 0; i < kFexOpts.size() && same; ++i) same = !kFexOpts[i].in_preset || !kFexOpts[i].names_preset || g_opt[i] == preset_value(i, p);
    if (same) return p;
  }
  return -1;
}

void settings_recheck() {
  int m = matching_preset();
  if (m >= 0) g_preset = m;
  g_custom = m < 0;
}

int changed_options(int cat) {
  int n = 0;
  for (size_t c = 0; c < kFexCats.size(); ++c)
    if (cat < 0 || int(c) == cat)
      for (int o : kFexCats[c].opts) n += g_opt[size_t(o)] != preset_value(size_t(o), kDefaultPreset);
  return n;
}

int changed_compat() {
  int n = (g_lender != kDefaultLender) + (g_lender_pos != kDefaultLenderPos) + (g_lender_max != kDefaultLenderMax);
  for (int o : kCompatOpts) n += g_opt[size_t(o)] != compat_default(size_t(o));
  return n;
}

bool settings_at_defaults() { return g_mods.empty() && !changed_compat() && !changed_options(-1) && g_opt[kOptCorner] == row_default(kOptCorner); }

void settings_defaults() {
  g_opt.clear();
  apply_preset(kDefaultPreset);
  g_lender = kDefaultLender;
  g_lender_pos = kDefaultLenderPos;
  g_lender_max = kDefaultLenderMax;
  g_mods.clear();
}

void settings_from(const SettingLines& kv);

// "Recommended": the shared settings, chosen like a profile.
struct SettingState { int preset; bool custom; std::vector<int> opt; bool lender; int pos, max; std::vector<std::string> mods; };
SettingState settings_state() { return {g_preset, g_custom, g_opt, g_lender, g_lender_pos, g_lender_max, g_mods}; }
void settings_put(const SettingState& s) {
  g_preset = s.preset, g_custom = s.custom, g_opt = s.opt, g_lender = s.lender, g_lender_pos = s.pos, g_lender_max = s.max, g_mods = s.mods;
}
bool g_recommended = false;
std::unique_ptr<SettingState> g_before;   // what Recommended replaced, so going past it changes nothing
bool has_recommended() { return V.set_appid && !g_shared.empty(); }
bool hand_changed() { return g_custom && !g_recommended; }

// The HUD and its corner are the player's taste, not the game's needs. Modules stay unless the shared settings name some.
void settings_replace(const SettingLines& kv) {
  const int hud = g_opt[kOptHud], corner = g_opt[kOptCorner];
  const std::vector<std::string> mods = g_mods;
  settings_defaults();
  g_mods = mods;
  settings_from(kv);
  g_opt[kOptHud] = hud;
  g_opt[kOptCorner] = corner;
}

bool matches_recommended() {
  if (!has_recommended()) return false;
  const SettingState now = settings_state();
  settings_replace(g_shared);
  const SettingState want = settings_state();
  settings_put(now);
  return now.opt == want.opt && now.lender == want.lender && now.pos == want.pos && now.max == want.max && now.mods == want.mods;
}

void settings_load() {
  if (g_set_loaded && g_set_loaded_for == V.set_appid) return;
  g_set_loaded = true;
  g_set_loaded_for = V.set_appid;
  g_game_own = V.set_appid && game_has_own(V.set_appid);
  settings_defaults();
  g_before.reset();
  FILE* f = std::fopen(g_game_own ? game_settings_path(V.set_appid).c_str() : kPresetFile, "r");
  if (!f) {
    g_recommended = matches_recommended();
    return;
  }
  SettingLines kv;
  char line[1024];
  while (std::fgets(line, sizeof line, f)) {
    std::string s(line);
    while (!s.empty() && (s.back() == '\n' || s.back() == '\r' || s.back() == ' ')) s.pop_back();
    size_t eq = s.find('=');
    if (eq != std::string::npos) kv.emplace_back(s.substr(0, eq), s.substr(eq + 1));
  }
  std::fclose(f);
  settings_from(kv);
  g_recommended = matches_recommended();
}

// On top of the defaults. Unknown keys and values are ignored.
void settings_from(const SettingLines& kv) {
  int legacy = kDefaultPreset;   // same fallback as wine.nro
  for (auto& [k, v] : kv)
    if (k == "preset")
      for (int i = 0; i < kNumPresets; ++i)
        if (v == kPresets[i].key) apply_preset(legacy = i);
  // Same fallback as wine.nro.
  g_lender = kPresets[legacy].legacy_lender;
  // Older files hold every value, chosen or not: there the old defaults mean "default". Same in wine.nro.
  bool old_stacks = true, old_lender_pos = true;
  for (auto& [k, v] : kv) {
    old_stacks &= k != "stack_defaults";
    old_lender_pos &= k != "lender_defaults";
  }
  for (auto& [k, v] : kv) {
    if (old_stacks && ((k == "fex.CallRetStackKB" && v == "4096") || (k == "mem.kernel_stack_kb" && v == "1024"))) continue;
    if (old_lender_pos && k == "lender_pos" && v == "middle") continue;
    if (k == "lender") g_lender = v != "off";
    if (k == "modules") g_mods = module_ids(v);
    if (k == "lender_pos")   // same fallback as wine.nro
      for (int i = 0; i < kNumLenderPos; ++i)
        if (v == kLenderPos[i].key) g_lender_pos = i;
    if (k == "lender_max_mb") {   // same rounding as wine.nro
      int mb = std::clamp(std::atoi(v.c_str()), 0, kLenderMaxTop);
      mb = (mb + kLenderMaxStep / 2) / kLenderMaxStep * kLenderMaxStep;
      g_lender_max = mb < kLenderMaxStep ? kLenderMaxStep : mb > kLenderMaxTop ? kLenderMaxTop : mb;
    }
    for (size_t i = 0; i < kFexOpts.size(); ++i) {
      int j = opt_index(kFexOpts[i], v);
      if (k == std::string(kFexOpts[i].prefix) + kFexOpts[i].key && j >= 0) g_opt[i] = j;
    }
  }
  settings_recheck();
}

void settings_save() {
  g_before.reset();
  g_recommended = matches_recommended();
  mkdir(SG_DIR "/wine", 0777);
  if (V.set_appid) mkdir(SG_DIR "/wine/games", 0777);
  const std::string path = V.set_appid ? game_settings_path(V.set_appid) : std::string(kPresetFile);
  std::string tmp = path + ".tmp";
  bool ok = false;
  if (FILE* f = std::fopen(tmp.c_str(), "w")) {
    ok = std::fprintf(f, "preset=%s\nstack_defaults=2\nlender_defaults=2\nlender=%s\nlender_pos=%s\nlender_max_mb=%d\n", g_custom ? "custom" : kPresets[g_preset].key,
                      g_lender ? "on" : "off", kLenderPos[g_lender_pos].key, g_lender_max) > 0;
    for (size_t i = 0; i < kFexOpts.size(); ++i)
      ok &= std::fprintf(f, "%s%s=%s\n", kFexOpts[i].prefix, kFexOpts[i].key, kFexOpts[i].values[size_t(g_opt[i])].v) > 0;
    if (V.set_appid && !g_mods.empty()) ok &= std::fprintf(f, "modules=%s\n", module_list(g_mods).c_str()) > 0;
    ok &= std::fclose(f) == 0;
    if (ok) { std::remove(path.c_str()); ok = std::rename(tmp.c_str(), path.c_str()) == 0; }
    if (!ok) std::remove(tmp.c_str());
  }
  if (!ok) toast_error(trf("err.save_failed", {path}));
  g_set_saved = ok;
  if (ok && V.set_appid) g_game_own = g_own_cache[V.set_appid] = true;
}

bool module_on(const std::string& id) { return std::find(g_mods.begin(), g_mods.end(), id) != g_mods.end(); }

void modules_look() {
  g_mod_have.clear();
  for (const Module& m : g_offered) g_mod_have[m.id] = module_installed(m.id);
}

void modules_fetch() {
  for (const Module& m : g_offered) {
    if (!module_on(m.id) || g_mod_have[m.id] >= m.version) continue;
    if (V.offline) toast_error(trf("launch.module.offline", {m.name}));
    else if (!module_install(m)) toast_error(tr("launch.updating"));
    else continue;
    return;
  }
}

void module_toggle(const Module& m) {
  if (module_on(m.id)) {
    g_mods.erase(std::find(g_mods.begin(), g_mods.end(), m.id));
    module_cancel(m.id);
    for (const Module& o : g_offered)
      if (module_on(o.id) && std::find(o.needs.begin(), o.needs.end(), m.id) != o.needs.end()) {
        g_mods.erase(std::find(g_mods.begin(), g_mods.end(), o.id));
        toast_info(trf("msg.module_needs", {o.name, m.name}));
      }
  } else {
    std::vector<std::string> want = g_mods;
    want.insert(want.begin(), m.id);   // the first one wins a conflict
    const std::vector<std::string> before = g_mods;
    g_mods = modules_resolve(want, g_offered);
    for (const Module& o : g_offered)
      if (!module_on(o.id) && std::find(before.begin(), before.end(), o.id) != before.end())
        toast_info(trf("msg.module_conflict", {o.name, m.name}));
  }
  settings_save();
  modules_fetch();
}

void modules_turn_on(uint32_t appid, const std::vector<std::string>& ids, const std::vector<Module>& offered) {
  const uint32_t open = V.set_appid;
  auto look_at = [](uint32_t id) {
    V.set_appid = id;
    g_set_loaded = false;
    settings_load();
  };
  look_at(appid);
  std::vector<std::string> want = g_mods;
  want.insert(want.end(), ids.begin(), ids.end());
  g_mods = modules_resolve(want, offered);
  settings_save();
  look_at(open);
}

void module_delete(const Module& m) {
  if (!module_remove(m.id)) toast_error(trf("msg.module_kept", {m.name}));
  else if (module_on(m.id)) module_toggle(m);   // or it would come back at the next launch
  modules_look();
}

void choose_profile(int step) {
  const int n = kNumPresets + has_recommended();   // Recommended comes last
  const int p = hand_changed() ? (step > 0 ? g_preset : (g_preset + n - 1) % n)
                               : ((g_recommended ? kNumPresets : g_preset) + n + step) % n;
  std::unique_ptr<SettingState> before;
  if (p == kNumPresets) {
    before = std::make_unique<SettingState>(settings_state());
    settings_replace(g_shared);   // its modules download when the game opens
  } else {
    if (g_before) settings_put(*g_before);
    else if (g_recommended) settings_replace({});
    apply_preset(p);
  }
  settings_save();
  g_before = std::move(before);
  g_recommended = p == kNumPresets;   // a profile may have the same values
}

void settings_use_global() {
  std::remove(game_settings_path(V.set_appid).c_str());
  g_own_cache[V.set_appid] = false;
  g_set_loaded = false;
  settings_load();
  g_set_saved = true;
}

void store_groups_changed();

void choose_session_plugin(bool on) {
  const bool ok = session_plugin_set(on);
  V.pending_log = std::string("ui: session plugin: ") + (on ? "install" : "no") + (ok ? "" : " (failed)");
  if (!ok) toast_error(tr("plugin.failed"));
  V.plugin_starting = ok && on && session_plugin_launch();
  if (ok && on && !V.plugin_starting) {
    V.pending_log += " (not started: " + session_plugin_detail() + ")";
    toast_info(tr("plugin.installed"));
  }
}

bool settings_change(SetRowRef r, int step) {
  switch (r.kind) {
    case SetRow::Own:
      if (g_game_own) settings_use_global();
      else settings_save();
      return true;
    case SetRow::Profile:
      choose_profile(step);
      return true;
    case SetRow::Module: module_toggle(g_offered[size_t(r.idx)]); return true;
    case SetRow::Lender: g_lender = !g_lender; break;
    case SetRow::LenderPos: g_lender_pos = (g_lender_pos + kNumLenderPos + step) % kNumLenderPos; break;
    case SetRow::LenderMax: {
      const int mb = g_lender_max + step * kLenderMaxStep;
      if (mb < kLenderMaxStep || mb > kLenderMaxTop) return true;
      g_lender_max = mb;
      break;
    }
    case SetRow::RamWarn: {
      const int n = int(sizeof kRamWarnSteps / sizeof kRamWarnSteps[0]);
      int i = 0;
      while (i < n - 1 && kRamWarnSteps[i] != ram_warn_gb()) i++;
      i = std::clamp(i + step, 0, n - 1);
      if (!set_setting("ram_warning", std::to_string(kRamWarnSteps[i]))) toast_error(trf("err.save_failed", {SG_SETTINGS_FILE}));
      g_ram_warn = kRamWarnSteps[i];
      store_groups_changed();
      return true;
    }
    case SetRow::Language: {
      const std::vector<int> c = i18n_choices();
      const int n = int(c.size());
      int i = 0;
      while (i < n && c[size_t(i)] != i18n_choice()) i++;
      i = i < n ? (i + n + step) % n : 0;
      g_lang_saved = i18n_set_choice(c[size_t(i)]);
      return true;
    }
    case SetRow::GameLanguage: {
      const std::vector<Language>& all = i18n_languages();
      const int n = int(all.size()) + 1;
      int i = 0;
      for (int k = 0; k < int(all.size()); k++)
        if (game_lang_forced(V.set_appid) == all[size_t(k)].steam) i = k + 1;
      i = (i + n + step) % n;
      const std::string steam = i ? all[size_t(i - 1)].steam : "";
      g_game_lang_saved = i18n_set_game_forced(V.set_appid, steam);
      g_game_lang_cache[V.set_appid] = steam;
      if (!g_game_lang_saved) toast_error(trf("err.save_failed", {i18n_game_file(V.set_appid)}));
      return true;
    }
    case SetRow::CloudSync:
      if (!sg_set_cloud_sync(!sg_cloud_sync())) toast_error(trf("err.save_failed", {SG_SETTINGS_FILE}));
      return true;
    case SetRow::SessionPlugin:
      choose_session_plugin(session_plugin_state() != SessionPlugin::On);
      return true;
    case SetRow::Offline: {
      const bool on = !g_offline_start;
      const bool ok = sg_set_offline_mode(on);
      if (ok) g_offline_start = on;
      else toast_error(trf("err.save_failed", {SG_SETTINGS_FILE}));
      return true;
    }
    case SetRow::Option: {
      int n = int(kFexOpts[size_t(r.idx)].values.size());
      g_opt[size_t(r.idx)] = (g_opt[size_t(r.idx)] + n + step) % n;
      settings_recheck();
      break;
    }
    default: return false;
  }
  settings_save();
  return true;
}

void settings_restore_category(int cat) {
  for (int o : kFexCats[size_t(cat)].opts) g_opt[size_t(o)] = preset_value(size_t(o), kDefaultPreset);
  settings_recheck();
  settings_save();
}

void settings_restore_compat() {
  g_lender = kDefaultLender;
  g_lender_pos = kDefaultLenderPos;
  g_lender_max = kDefaultLenderMax;
  for (int o : kCompatOpts) g_opt[size_t(o)] = compat_default(size_t(o));
  settings_recheck();
  settings_save();
}

void settings_restore_all() {
  settings_defaults();
  settings_save();
}

double now_s() { return g_system.GetElapsedTime(); }

void logf(const char* fmt, ...) __attribute__((format(printf, 1, 2)));
void logf(const char* fmt, ...) {
  if (!g_log) return;
  char line[512];
  va_list ap;
  va_start(ap, fmt);
  std::vsnprintf(line, sizeof line, fmt, ap);
  va_end(ap);
  g_log(line);
}

bool file_exists(const std::string& p) {
  struct stat st;
  return stat(p.c_str(), &st) == 0;
}

std::string esc(const std::string& s) {
  std::string out;
  out.reserve(s.size() + 8);
  for (char c : s) {
    switch (c) {
      case '&': out += "&amp;"; break;
      case '<': out += "&lt;"; break;
      case '>': out += "&gt;"; break;
      case '"': out += "&quot;"; break;
      default: out += c;
    }
  }
  return out;
}

std::string fmt_size(uint64_t b) {
  char t[32];
  double v = double(b);
  if (v >= 1024.0 * 1024 * 1024) std::snprintf(t, sizeof t, "%.1f GB", v / (1024.0 * 1024 * 1024));
  else if (v >= 1024.0 * 1024) std::snprintf(t, sizeof t, "%.0f MB", v / (1024.0 * 1024));
  else std::snprintf(t, sizeof t, "%.0f KB", v / 1024.0);
  for (char* p = t; *p; p++)
    if (*p == '.') *p = i18n_decimal();
  return t;
}

std::string fmt_eta(double s) {
  if (s < 60) return trf("eta.s", {std::to_string(int(s) + 1)});
  if (s < 3600) return trf("eta.min", {std::to_string(int(s / 60) + 1)});
  char m[8];
  std::snprintf(m, sizeof m, "%02d", int(s / 60) % 60);
  return trf("eta.h", {std::to_string(int(s / 3600)), m});
}

const char* type_label(const std::string& t) {
  if (t == "game") return tr("type.game");
  if (t == "application") return tr("type.application");
  if (t == "tool") return tr("type.tool");
  if (t == "demo") return tr("type.demo");
  if (t == "beta") return tr("type.beta");
  return tr("type.app");
}

std::string ph_colour(uint32_t appid) {
  uint32_t h = appid * 2654435761u;
  char t[16];
  std::snprintf(t, sizeof t, "#%02x%02x%02x", 0x30 + (h & 0x3F), 0x34 + ((h >> 8) & 0x3F), 0x48 + ((h >> 16) & 0x4F));
  return t;
}

Rml::Element* el(const char* id) { return g_doc ? g_doc->GetElementById(id) : nullptr; }

void set_rml(const char* id, const std::string& rml) {
  std::string& last = V.texts[id];
  if (last == rml) return;
  Rml::Element* e = el(id);
  if (!e) return;
  last = rml;
  e->SetInnerRML(rml);
  V.dirty = true;
}
void set_text(const char* id, const std::string& text) { set_rml(id, esc(text)); }

void set_class(Rml::Element* e, const char* cls, bool on) {
  if (!e || e->IsClassSet(cls) == on) return;
  e->SetClass(cls, on);
  V.dirty = true;
}
void set_class(const char* id, const char* cls, bool on) { set_class(el(id), cls, on); }
void set_bar(const char* id, double pct) {
  Rml::Element* f = el(id);
  if (!f) return;
  const Rml::Property w(float(pct), Rml::Unit::PERCENT);
  const Rml::Property* cur = f->GetLocalProperty(Rml::PropertyId::Width);
  if (cur && *cur == w) return;
  f->SetProperty(Rml::PropertyId::Width, w);
  V.dirty = true;
}

// Runs again when the language changes.
void apply_static_texts(Rml::Element* e) {
  if (!e) return;
  const Rml::String key = e->GetAttribute<Rml::String>("data-i18n", "");
  if (!key.empty()) {
    e->SetInnerRML(esc(tr(key.c_str())));
    return;
  }
  for (int i = 0; i < e->GetNumChildren(); i++) apply_static_texts(e->GetChild(i));
}

// A theme without #toasts gets one built here.
struct Toast {
  std::string text;
  bool error = false;
  double until = 0;
};
std::vector<Toast> g_toasts;
std::string g_toast_sig = "-";
bool g_toast_inline = false;
constexpr double kToastInfoS = 4.5, kToastErrorS = 9.0;
constexpr char kToastBoxStyle[] =
    "position: absolute; right: 40px; top: 6px; width: 760px; z-index: 10; display: block;";
constexpr char kToastStyle[] =
    "display: block; height: 34px; line-height: 34px; margin-bottom: 6px; padding: 0px 16px; border-radius: 8px; "
    "font-size: 16px; white-space: nowrap; overflow: hidden; text-overflow: ellipsis;";

void toast(const std::string& msg, bool error) {
  if (msg.empty()) return;
  for (size_t i = 0; i < g_toasts.size(); i++)
    if (g_toasts[i].text == msg) {
      g_toasts.erase(g_toasts.begin() + long(i));
      break;
    }
  g_toasts.insert(g_toasts.begin(), Toast{msg, error, now_s() + (error ? kToastErrorS : kToastInfoS)});
  V.dirty = true;
}
void toast_error(const std::string& msg) { toast(msg, true); }
void toast_info(const std::string& msg) { toast(msg, false); }

void toasts_clear() {
  if (g_toasts.empty()) return;
  g_toasts.clear();
  V.dirty = true;
}

// Same motion as horizon_splash.c.
void update_starting() {
  set_class("start", "show", V.starting != 0);
  if (!V.starting) return;
  Rml::Element *bar = el("start-bar"), *fill = el("start-fill");
  if (bar && fill) {
    const float room = bar->GetClientWidth() - fill->GetClientWidth();
    const double t = std::fmod(now_s(), 1.8) / 1.8;
    fill->SetProperty("left", std::to_string(int((1.0 - std::cos(t * 6.2831853)) / 2 * room + 0.5)) + "px");
  }
  V.dirty = true;
}

void update_toasts() {
  if (!g_doc) return;
  const double t = now_s();
  const size_t before = g_toasts.size();
  g_toasts.erase(std::remove_if(g_toasts.begin(), g_toasts.end(), [&](const Toast& k) { return k.until <= t; }),
                 g_toasts.end());
  if (g_toasts.size() != before) V.dirty = true;
  Rml::Element* box = el("toasts");
  if (!box) {
    Rml::ElementPtr p = g_doc->CreateElement("div");
    p->SetId("toasts");
    p->SetAttribute("style", std::string(kToastBoxStyle));
    box = g_doc->AppendChild(std::move(p));
    g_toast_inline = true;
    g_toast_sig = "-";
  }
  const int max = std::clamp(box->GetAttribute<int>("data-max", 2), 1, 6);
  if (int(g_toasts.size()) > max) g_toasts.resize(size_t(max));
  set_class("top", "toasting", !g_toasts.empty());
  std::string rml;
  for (const Toast& k : g_toasts) {
    rml += k.error ? "<div class=\"toast error\"" : "<div class=\"toast info\"";
    if (g_toast_inline)
      rml += std::string(" style=\"") + kToastStyle +
             (k.error ? " background-color: #6a2626; color: #ffe0e0;\"" : " background-color: #1f4f5a; color: #d8f6ff;\"");
    rml += ">" + esc(k.text) + "</div>";
  }
  if (rml == g_toast_sig) return;
  g_toast_sig = rml;
  box->SetInnerRML(rml);
  V.dirty = true;
}

int attr_int(const char* id, const char* name, int def, int lo, int hi) {
  Rml::Element* e = el(id);
  int v = e ? e->GetAttribute<int>(name, def) : def;
  return std::clamp(v, lo, hi);
}

// The QR code is one pixel per module, the theme scales it by a whole factor to stay sharp.
class Provider : public TextureProvider {
 public:
  bool provide(const std::string& src, Pixels& out, bool& opaque) override {
    unsigned id = 0;
    int serial = 0;
    if (std::sscanf(src.c_str(), "cover:%u", &id) == 1 || std::sscanf(src.c_str(), "coverbig:%u", &id) == 1) {
      bool big = src.compare(0, 9, "coverbig:") == 0;
      auto it = V.covers.find(id);
      if (it != V.covers.end() && it->second.state == CoverState::Ok) out.copy_from(big ? it->second.big : it->second.grid);
      opaque = true;
      return true;
    }
    if (std::sscanf(src.c_str(), "avatar:%d", &serial) == 1 || std::sscanf(src.c_str(), "avatarbig:%d", &serial) == 1) {
      const Pixels& p = src.compare(0, 10, "avatarbig:") == 0 ? V.avatar_big : V.avatar_small;
      if (serial == V.avatar_serial && p.ok()) out.copy_from(p);
      opaque = false;
      return true;
    }
    if (src.compare(0, 4, "ach:") == 0) {
      auto it = V.ach_icons.find(src.substr(4));
      if (it != V.ach_icons.end() && it->second.state == AchIconState::Ok) out.copy_from(it->second.px);
      opaque = true;
      return true;
    }
    if (std::sscanf(src.c_str(), "hero:%d", &serial) == 1) {
      if (serial == V.hero_serial && V.hero.ok()) out.copy_from(V.hero);
      opaque = true;
      return true;
    }
    if (std::sscanf(src.c_str(), "qr:%d", &serial) == 1) {
      opaque = true;
      if (serial != V.qr_serial || V.qr.size <= 0) return true;
      const int border = 4, n = V.qr.size + 2 * border;
      if (!out.alloc(n, n)) return true;
      for (int y = 0; y < n; y++)
        for (int x = 0; x < n; x++) {
          int mx = x - border, my = y - border;
          bool dark = mx >= 0 && my >= 0 && mx < V.qr.size && my < V.qr.size && V.qr.at(mx, my);
          out.px[size_t(y) * n + x] = dark ? 0xFF1A1A1Au : 0xFFFFFFFFu;
        }
      return true;
    }
    return false;
  }
};
Provider g_provider;

#ifdef __SWITCH__
const char* const kThemeDirs[] = {"sdmc:/steamgrator/theme/", "romfs:/theme/"};
#endif

std::vector<std::string> theme_dirs() {
  std::vector<std::string> d;
#ifdef __SWITCH__
  for (const char* p : kThemeDirs) d.push_back(p);
#else
  const char* e = std::getenv("SG_THEME_DIR");
  std::string s = e && *e ? e : "theme";
  if (s.back() != '/') s += '/';
  d.push_back(s);
#endif
  return d;
}

bool load_fonts() {
  bool font = false;
  for (const std::string& dir : theme_dirs()) {
    std::string f = dir + "font.ttf";
    if (file_exists(f) && Rml::LoadFontFace(f, "sg", Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto, true)) {
      logf("ui: font %s", f.c_str());
      font = true;
      break;
    }
  }
#ifdef __SWITCH__
  // RmlUi keeps pointers into the fonts, so pl stays open until after Rml::Shutdown.
  if (R_SUCCEEDED(plInitialize(PlServiceType_User))) {
    g_pl_open = true;
    PlFontData fd;
    if (!font && R_SUCCEEDED(plGetSharedFontByType(&fd, PlSharedFontType_Standard)) && fd.address && fd.size) {
      font = Rml::LoadFontFace({reinterpret_cast<const Rml::byte*>(fd.address), size_t(fd.size)}, "sg",
                               Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto, true);
      if (font) logf("ui: system font (pl Standard)");
    }
    // Fallbacks for Chinese, extra kanji and Korean.
    static const PlSharedFontType kFallback[] = {PlSharedFontType_ChineseSimplified, PlSharedFontType_ExtChineseSimplified,
                                                 PlSharedFontType_ChineseTraditional, PlSharedFontType_KO};
    for (size_t i = 0; font && i < sizeof kFallback / sizeof kFallback[0]; i++) {
      if (R_SUCCEEDED(plGetSharedFontByType(&fd, kFallback[i])) && fd.address && fd.size)
        Rml::LoadFontFace({reinterpret_cast<const Rml::byte*>(fd.address), size_t(fd.size)}, "sg-" + std::to_string(i),
                          Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto, true);
    }
  } else if (!font) {
    logf("ui: plInitialize failed");
  }
#else
  const char* f = std::getenv("SG_FONT");
  if (!font && f && file_exists(f))
    font = Rml::LoadFontFace(f, "sg", Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto, true);
  const char* fb = std::getenv("SG_FONT_FALLBACK");
  if (font && fb && file_exists(fb)) Rml::LoadFontFace(fb, "sg-1", Rml::Style::FontStyle::Normal, Rml::Style::FontWeight::Auto, true);
#endif
  return font;
}

#ifdef __SWITCH__
bool overlay_file(const std::string& name, const void* data, size_t size) {
  const std::string path = std::string(SG_DIR "/overlay/") + name, tmp = path + ".tmp";
  // Through stdio, growing the file, 18 MB took 11 s.
  const int f = open(tmp.c_str(), O_WRONLY | O_CREAT | O_TRUNC, 0666);
  if (f < 0) return false;
  bool ok = ftruncate(f, off_t(size)) == 0;
  for (size_t at = 0; ok && at < size;) {
    const size_t n = std::min(size - at, size_t(1) << 20);
    ok = write(f, static_cast<const char*>(data) + at, n) == ssize_t(n);
    at += n;
  }
  ok &= close(f) == 0;
  if (ok) { std::remove(path.c_str()); ok = std::rename(tmp.c_str(), path.c_str()) == 0; }
  if (!ok) std::remove(tmp.c_str());
  return ok;
}
#endif

const AppEntry* find_app(uint32_t appid) {
  for (const AppEntry& a : V.all)
    if (a.appid == appid) return &a;
  return nullptr;
}

bool installing() { return V.phase == Phase::Installing; }

enum { kDlNone = 0, kDlRunning = 1, kDlQueued = 2, kDlInterrupted = 3 };
int dl_state(uint32_t appid) {
  if (installing() && V.install_appid == appid) return kDlRunning;
  if (std::find(V.queue.begin(), V.queue.end(), appid) != V.queue.end()) return kDlQueued;
  if (std::find(V.interrupted.begin(), V.interrupted.end(), appid) != V.interrupted.end()) return kDlInterrupted;
  return kDlNone;
}

bool on_pc(uint32_t appid) { return V.pc_games.count(appid) != 0; }

// Needs sh.mu.
void enqueue(Shared& sh, uint32_t appid) {
  if (dl_state(appid) == kDlRunning || std::find(sh.queue.begin(), sh.queue.end(), appid) != sh.queue.end()) return;
  sh.queue.push_back(appid);
  sh.queue_gen++;
  sh.message.clear();
  sh.gen++;
}

void dequeue(Shared& sh, uint32_t appid) {
  sh.queue.erase(std::remove(sh.queue.begin(), sh.queue.end(), appid), sh.queue.end());
  sh.queue_gen++;
  sh.gen++;
}

Screen pick_screen() {
  bool have_lib = !V.all.empty();
  const Screen game = V.ach_open ? Screen::Ach : Screen::Detail;
  switch (V.phase) {
    case Phase::Qr: return Screen::Login;
    case Phase::Error: return Screen::Error;
    case Phase::Installing:
    case Phase::Library: return V.settings ? Screen::Settings : V.detail ? game : Screen::Library;
    default:   // a reconnect keeps the library on screen
      if (have_lib) return V.settings ? Screen::Settings : V.detail ? game : Screen::Library;
      return Screen::Busy;
  }
}

void window_range(int& first, int& last) {
  int n = int(V.apps.size());
  first = std::min(n, V.lib_view * V.cols);
  last = std::min(n, (V.lib_view + V.lib_built) * V.cols);
}

std::vector<uint32_t> wanted_covers(Screen scr) {
  std::vector<uint32_t> want;
  double t = now_s();
  auto add = [&](uint32_t a) {
    if (!a || want.size() >= 40) return;
    auto it = V.covers.find(a);
    if (it != V.covers.end()) {
      if (it->second.state != CoverState::Failed) return;
      if (t - it->second.failed_at < 60.0) return;
    }
    if (std::find(want.begin(), want.end(), a) == want.end()) want.push_back(a);
  };
  if (scr == Screen::Detail) add(V.detail_appid);
  if (scr == Screen::Library || scr == Screen::Detail) {
    int n = int(V.apps.size()), first, last;
    window_range(first, last);
    if (V.sel < n) add(V.apps[size_t(V.sel)].appid);
    for (int i = first; i < last; i++) add(V.apps[size_t(i)].appid);
    for (int i = last; i < std::min(n, last + V.cols); i++) add(V.apps[size_t(i)].appid);
    for (int i = std::max(0, first - V.cols); i < first; i++) add(V.apps[size_t(i)].appid);
  }
  return want;
}

// Never drops one that is on screen.
void evict_covers() {
  size_t have = 0;
  for (auto& kv : V.covers) have += kv.second.state == CoverState::Ok;
  if (have <= kMaxCovers) return;
  int first, last;
  window_range(first, last);
  std::vector<uint32_t> keep;
  for (int i = first; i < last; i++) keep.push_back(V.apps[size_t(i)].appid);
  keep.push_back(V.detail_appid);
  keep.push_back(V.install_appid);
  std::vector<std::pair<uint64_t, uint32_t>> lru;
  for (auto& kv : V.covers)
    if (kv.second.state == CoverState::Ok && std::find(keep.begin(), keep.end(), kv.first) == keep.end())
      lru.push_back({kv.second.used, kv.first});
  std::sort(lru.begin(), lru.end());
  for (size_t i = 0; i < lru.size() && have > kMaxCovers - 8; i++, have--) {
    uint32_t a = lru[i].second;
    Rml::ReleaseTexture("cover:" + std::to_string(a));
    Rml::ReleaseTexture("coverbig:" + std::to_string(a));
    V.covers.erase(a);
  }
}

enum class GroupKind { Installed, All, Downloads };
struct Group { GroupKind kind; std::string id, name, empty; };
std::vector<Group> g_groups;

struct FilterRow {
  enum Kind { Clear, Header, Tag, Group, Order } kind;
  char section = 0;
  std::string id, label;
  int count = 0;
};
std::vector<FilterRow> g_filter_rows;

struct OrderDef { const char* id; const char* key; };
const OrderDef kOrders[] = {{"name", "order.name"}, {"name_desc", "order.name_desc"}, {"size", "order.size"}};
bool order_fits(const std::string& id) {
  const GroupKind g = g_groups[size_t(V.group)].kind;   // downloads keep the queue's order
  return g != GroupKind::Downloads && (id != "size" || g == GroupKind::Installed);
}
// The saved one, or by name where it doesn't fit.
std::string order_now() {
  if (V.order.empty()) V.order = setting("library_order");
  for (const OrderDef& o : kOrders)
    if (V.order == o.id && order_fits(V.order)) return V.order;
  return "name";
}
// The console has about 9 GB for the game, so 8 is what fits.
struct RamTag { const char* id; const char* key; int max_mb; };
const RamTag kRamTags[] = {
    {"ram:4", "filter.ram.upto4", 4096},   {"ram:8", "filter.ram.upto8", 8192}, {"ram:12", "filter.ram.upto12", 12288},
    {"ram:big", "filter.ram.over12", -1},  {"ram:unknown", "filter.ram.unknown", 0},
};

// An unknown type is never hidden by a type tag.
struct TypeTag { const char* id; const char* key; char kind; };
const TypeTag kTypeTags[] = {{"type:game", "filter.type.games", 'g'}, {"type:software", "filter.type.software", 's'}};
char app_kind(const std::string& type) {
  if (type == "game" || type == "demo" || type == "beta") return 'g';
  if (type == "application" || type == "tool") return 's';
  return 0;
}

const StoreInfo* store_of(uint32_t appid) {
  auto it = V.store.find(appid);
  return it == V.store.end() ? nullptr : &it->second;
}
// 0 when it doesn't, or when the store doesn't say.
int over_ram_mb(uint32_t appid) {
  const StoreInfo* si = store_of(appid);
  return ram_warn_gb() > 0 && si && si->ram_mb > ram_warn_gb() * 1024 ? si->ram_mb : 0;
}
std::string ram_text(int mb) {
  if (mb % 1024 == 0) return std::to_string(mb / 1024) + " GB";
  if (mb > 1024) {
    char b[16];
    std::snprintf(b, sizeof b, "%.1f GB", mb / 1024.0);
    for (char* c = b; *c; c++)
      if (*c == '.') *c = i18n_decimal();
    return b;
  }
  return std::to_string(mb) + " MB";
}

bool in_group(const Group& g, const AppEntry& a) {
  switch (g.kind) {
    case GroupKind::Installed: return a.installed;
    case GroupKind::All: return true;
    case GroupKind::Downloads: return dl_state(a.appid) != kDlNone;
  }
  return false;
}

bool has_tag(const std::string& id, const AppEntry& a) {
  if (id.compare(0, 5, "type:") == 0) {
    for (const TypeTag& t : kTypeTags)
      if (id == t.id) return app_kind(a.type) == t.kind;
    return false;
  }
  const StoreInfo* si = store_of(a.appid);
  if (id.compare(0, 4, "ram:") == 0) {
    const int mb = si ? si->ram_mb : 0;
    for (const RamTag& t : kRamTags)
      if (id == t.id) return t.max_mb == 0 ? mb <= 0 : t.max_mb < 0 ? mb > 12288 : mb > 0 && mb <= t.max_mb;
    return false;
  }
  if (id.compare(0, 6, "genre:") == 0)
    return si && std::find(si->genres.begin(), si->genres.end(), id.substr(6)) != si->genres.end();
  if (id.compare(0, 4, "col:") == 0)
    for (const UserCollection& c : V.collections)
      if (id.compare(4, std::string::npos, c.id) == 0) return std::find(c.apps.begin(), c.apps.end(), a.appid) != c.apps.end();
  return false;
}

char filter_section(const std::string& id) {
  return id.empty() ? 'g' : id[0] == 't' ? 't' : id[0] == 'r' ? 'r' : id[0] == 'c' ? 'c' : 'g';
}

bool passes_filters(const AppEntry& a) {
  for (char sec : {'t', 'r', 'c', 'g'}) {
    if (sec == 't' && !app_kind(a.type)) continue;
    bool any = false, hit = false;
    for (const std::string& f : V.filters)
      if (filter_section(f) == sec) {
        any = true;
        if (!hit && has_tag(f, a)) hit = true;
      }
    if (any && !hit) return false;
  }
  return true;
}

bool filter_on(const std::string& id) { return std::find(V.filters.begin(), V.filters.end(), id) != V.filters.end(); }

// V.group_name survives the rebuild, V.group is only an index.
void build_groups() {
  g_groups = {{GroupKind::Installed, "installed", tr("group.installed"), tr("group.installed.empty")},
              {GroupKind::All, "all", tr("group.all"), tr("group.all.empty")},
              {GroupKind::Downloads, "downloads", tr("group.downloads"), tr("group.downloads.empty")}};
  V.group = 0;
  for (size_t i = 0; i < g_groups.size(); i++)
    if (g_groups[i].id == V.group_name) V.group = int(i);
  V.group_name = g_groups[size_t(V.group)].id;
}

bool matches(const AppEntry& a);

// Unticks tags that no longer exist, like genres in the old language.
void build_filter_rows() {
  g_filter_rows.clear();
  std::vector<const AppEntry*> scope;
  for (const AppEntry& a : V.all)
    if (in_group(g_groups[size_t(V.group)], a) && matches(a)) scope.push_back(&a);
  auto count = [&](const std::string& id) {
    int n = 0;
    for (const AppEntry* a : scope) n += has_tag(id, *a);
    return n;
  };
  g_filter_rows.push_back({FilterRow::Header, 0, "", tr("filter.section.show"), 0});
  for (const Group& g : g_groups)
    g_filter_rows.push_back({FilterRow::Group, 0, g.id, g.name, int(std::count_if(V.all.begin(), V.all.end(), [&](const AppEntry& a) {
                               return in_group(g, a) && matches(a) && passes_filters(a);
                             }))});
  if (order_fits("name")) g_filter_rows.push_back({FilterRow::Header, 0, "", tr("filter.section.order"), 0});
  for (const OrderDef& o : kOrders)
    if (order_fits(o.id)) g_filter_rows.push_back({FilterRow::Order, 0, o.id, tr(o.key), 0});
  g_filter_rows.push_back({FilterRow::Clear, 0, "", "", 0});
  g_filter_rows.push_back({FilterRow::Header, 't', "", tr("filter.section.type"), 0});
  for (const TypeTag& t : kTypeTags) g_filter_rows.push_back({FilterRow::Tag, 't', t.id, tr(t.key), count(t.id)});
  g_filter_rows.push_back({FilterRow::Header, 'r', "", tr("filter.section.ram"), 0});
  for (const RamTag& t : kRamTags) g_filter_rows.push_back({FilterRow::Tag, 'r', t.id, tr(t.key), count(t.id)});
  bool header = false;
  for (const UserCollection& c : V.collections) {
    const std::string id = "col:" + c.id;
    bool owned = false;
    for (const AppEntry& a : V.all)
      if (std::find(c.apps.begin(), c.apps.end(), a.appid) != c.apps.end()) {
        owned = true;
        break;
      }
    if (!owned) continue;
    if (!header) g_filter_rows.push_back({FilterRow::Header, 'c', "", tr("filter.section.collections"), 0});
    header = true;
    g_filter_rows.push_back({FilterRow::Tag, 'c', id, c.name, count(id)});
  }
  std::map<std::string, int> in_lib;
  for (const AppEntry& a : V.all)
    if (const StoreInfo* si = store_of(a.appid))
      for (const std::string& gname : si->genres) in_lib[gname]++;
  std::vector<std::pair<int, std::string>> genres;
  for (auto& kv : in_lib) genres.push_back({-kv.second, kv.first});
  std::sort(genres.begin(), genres.end());
  if (!genres.empty()) g_filter_rows.push_back({FilterRow::Header, 'g', "", tr("filter.section.genres"), 0});
  for (auto& g : genres) g_filter_rows.push_back({FilterRow::Tag, 'g', "genre:" + g.second, g.second, count("genre:" + g.second)});
  for (size_t i = 0; i < V.filters.size();) {
    bool found = false;
    for (const FilterRow& r : g_filter_rows) found |= r.kind == FilterRow::Tag && r.id == V.filters[i];
    if (found) i++;
    else V.filters.erase(V.filters.begin() + long(i));
  }
  V.filter_sel = std::clamp(V.filter_sel, 0, int(g_filter_rows.size()) - 1);
  if (g_filter_rows[size_t(V.filter_sel)].kind == FilterRow::Header) V.filter_sel++;
}

bool matches(const AppEntry& a) {
  if (V.search.empty()) return true;
  if (std::to_string(a.appid) == V.search) return true;
  std::string name = a.name, q = V.search;
  for (char& c : name) c = char(std::tolower((unsigned char)c));
  for (char& c : q) c = char(std::tolower((unsigned char)c));
  size_t i = 0;
  while (i < q.size()) {
    while (i < q.size() && q[i] == ' ') i++;
    size_t j = q.find(' ', i);
    if (j == std::string::npos) j = q.size();
    if (j > i && name.find(q.substr(i, j - i)) == std::string::npos) return false;
    i = j;
  }
  return true;
}

void apply_group() {
  build_filter_rows();
  V.apps.clear();
  for (const AppEntry& a : V.all)
    if (in_group(g_groups[size_t(V.group)], a) && matches(a) && passes_filters(a)) V.apps.push_back(a);
  if (g_groups[size_t(V.group)].kind == GroupKind::Downloads) {
    auto key = [](const AppEntry& a) {
      int st = dl_state(a.appid);
      if (st == kDlQueued) return 1 + int(std::find(V.queue.begin(), V.queue.end(), a.appid) - V.queue.begin());
      return st == kDlRunning ? 0 : 1 << 20;
    };
    std::stable_sort(V.apps.begin(), V.apps.end(), [&](const AppEntry& x, const AppEntry& y) { return key(x) < key(y); });
  }
  const std::string order = order_now();   // V.all is sorted by name
  if (order == "name_desc") std::reverse(V.apps.begin(), V.apps.end());
  if (order == "size") std::stable_sort(V.apps.begin(), V.apps.end(), [](const AppEntry& x, const AppEntry& y) { return x.size > y.size; });
  V.grid_sig.clear();
  V.sel = 0;
  V.top_row = 0;
  V.lib_sc.stop();
  V.lib_sc.snap = true;   // don't scroll from the old list's position
  for (size_t i = 0; i < V.apps.size(); i++)
    if (V.apps[i].appid == V.sel_appid) V.sel = int(i);
  V.dirty = true;
}

// An unchanged set keeps its scroll position.
void store_groups_changed() {
  build_filter_rows();
  if (!V.filters.empty()) {
    std::vector<uint32_t> now;
    for (const AppEntry& a : V.all)
      if (in_group(g_groups[size_t(V.group)], a) && matches(a) && passes_filters(a)) now.push_back(a.appid);
    bool same = now.size() == V.apps.size();
    if (same) {   // the order may differ, compare as sets
      std::vector<uint32_t> was;
      for (const AppEntry& a : V.apps) was.push_back(a.appid);
      std::sort(now.begin(), now.end());
      std::sort(was.begin(), was.end());
      same = now == was;
    }
    if (!same) apply_group();
  }
  V.dirty = true;
}

void filters_changed() {
  apply_group();
  V.dirty = true;
}

// Needs sh.mu.
void ach_ask(Shared& sh, uint32_t appid) {
  sh.ach_want = appid;
  V.ach_loading = true;
  V.dirty = true;
}

// Needs sh.mu.
void ach_close(Shared& sh) {
  V.ach_open = V.ach_loading = false;
  sh.ach_want = 0;
  sh.ach_icon_want.clear();
  V.ach_want_published.clear();
  V.ach = AchList();
  V.ach_rows.clear();
  for (auto& kv : V.ach_icons)
    if (kv.second.state == AchIconState::Ok) Rml::ReleaseTexture("ach:" + kv.first);
  V.ach_icons.clear();
  V.dirty = true;
}

std::vector<std::string> ach_wanted_icons() {
  std::vector<std::string> want;
  if (!V.ach_open) return want;
  const double t = now_s();
  const int n = int(V.ach_rows.size());
  auto add = [&](int from, int to) {
    for (int i = std::max(0, from); i < std::min(n, to); i++) {
      const int k = V.ach_rows[size_t(i)];
      if (k < 0 || k >= int(V.ach.items.size())) continue;
      const std::string& icon = V.ach.items[size_t(k)].icon;
      if (icon.empty() || std::find(want.begin(), want.end(), icon) != want.end()) continue;
      auto it = V.ach_icons.find(icon);
      if (it != V.ach_icons.end() && (it->second.state != AchIconState::Failed || t - it->second.failed_at < 30.0)) continue;
      want.push_back(icon);
    }
  };
  add(V.ach_view, V.ach_view + V.ach_built);
  add(V.ach_view + V.ach_built, V.ach_view + V.ach_built + V.ach_shown);
  add(V.ach_view - V.ach_shown, V.ach_view);
  return want;
}

// Needs sh.mu.
void ach_sync(Shared& sh, Phase old_phase) {
  if (sh.ach_ready.appid) {   // may belong to a page already closed or another account
    if (V.ach_open && sh.ach_ready.appid == V.detail_appid && sh.ach_ready.steamid == sh.steamid) {
      V.ach = static_cast<AchList&&>(sh.ach_ready);
      V.ach_loading = false;
      V.ach_rows.clear();
      const int n = int(V.ach.items.size()), un = std::clamp(V.ach.unlocked, 0, n);
      if (un) V.ach_rows.push_back(-1);
      for (int i = 0; i < un; i++) V.ach_rows.push_back(i);
      if (un < n) V.ach_rows.push_back(-2);
      for (int i = un; i < n; i++) V.ach_rows.push_back(i);
      V.ach_sig.clear();
      V.dirty = true;
    }
    sh.ach_ready = AchList();
  }
  // The download was keeping the session busy, now Steam can answer.
  if (V.ach_open && !V.ach_loading && old_phase == Phase::Installing && V.phase == Phase::Library && !V.offline &&
      (V.ach.cached || V.ach.state == AchState::NoCache))
    ach_ask(sh, V.detail_appid);
  for (AchIcon& r : sh.ach_icons_ready) {
    if (!V.ach_open || r.appid != V.detail_appid) continue;
    AchIconEntry& e = V.ach_icons[r.icon];
    e.state = r.state == AchIconState::Ok && !r.px.ok() ? AchIconState::Missing : r.state;
    e.px = static_cast<Pixels&&>(r.px);
    e.used = ++V.use_clock;
    e.failed_at = now_s();
    V.dirty = true;
  }
  sh.ach_icons_ready.clear();
  std::vector<std::string> want = ach_wanted_icons();
  if (want != V.ach_want_published) {
    V.ach_want_published = want;
    sh.ach_icon_appid = V.detail_appid;
    sh.ach_icon_want.swap(want);
  }
}

void evict_ach_icons() {
  if (V.ach_icons.size() <= kMaxAchIcons) return;
  std::vector<std::pair<uint64_t, std::string>> lru;
  for (auto& kv : V.ach_icons) lru.push_back({kv.second.used, kv.first});
  std::sort(lru.begin(), lru.end());
  for (size_t i = 0; i + (kMaxAchIcons - 16) < lru.size(); i++) {
    Rml::ReleaseTexture("ach:" + lru[i].second);
    V.ach_icons.erase(lru[i].second);
  }
}

void sync(Shared& sh) {
  std::lock_guard<std::mutex> l(sh.mu);
  const Phase old_phase = V.phase;
  const uint32_t old_install = V.install_appid;
  if (sh.gen != V.seen_gen) {
    V.seen_gen = sh.gen;
    V.phase = sh.phase;
    V.message = sh.message;
    V.qr_url = sh.qr_url;
    V.account = sh.account;
    V.install_appid = sh.install_appid;
    V.install_name = sh.install_name;
    V.log_tail = sh.log_tail;
    V.offline = sh.offline;
    V.persona = sh.persona;
    V.saved_accounts = sh.saved_accounts;
    V.saves = sh.save_conflicts;
    V.leaving = sh.save_leaving;
    V.dirty = true;
  }
  if (sh.session_gen != V.seen_session_gen) {
    const bool first = V.seen_session_gen < 0;
    V.seen_session_gen = sh.session_gen;
    V.switching = false;
    if (!first) {
      for (auto it = V.covers.begin(); it != V.covers.end();) {   // the offline session only had placeholders
        if (it->second.state != CoverState::Ok) it = V.covers.erase(it);
        else ++it;
      }
      V.want_published.clear();
      ach_close(sh);
      V.detail = V.settings = V.filter_open = false;
      V.confirm_delete = 0;
      V.sel = V.top_row = 0;
      V.lib_sc.snap = true;
      V.search.clear();
      V.hero.reset();
      V.hero_appid = 0;
      V.grid_sig.clear();
      V.dirty = true;
    }
  }
  if (sh.avatar_gen != V.seen_avatar_gen) {
    V.seen_avatar_gen = sh.avatar_gen;
    Rml::ReleaseTexture("avatar:" + std::to_string(V.avatar_serial));
    Rml::ReleaseTexture("avatarbig:" + std::to_string(V.avatar_serial));
    V.avatar_serial++;
    V.avatar_small.copy_from(sh.avatar_small);
    V.avatar_big.copy_from(sh.avatar_big);
    if (!sh.avatar_small.ok()) V.avatar_small.reset();
    if (!sh.avatar_big.ok()) V.avatar_big.reset();
    V.texts.erase("avatar");   // same RML, but the picture changed
    V.texts.erase("acct-avatar");
    V.dirty = true;
  }
  // Login and the error screen show theirs in place.
  if (!sh.message.empty()) {
    const Screen s = pick_screen();
    if (s == Screen::Library || s == Screen::Detail || s == Screen::Settings || s == Screen::Ach) {
      if (sh.message_error) toast_error(sh.message);
      else toast_info(sh.message);
      sh.message.clear();
      V.message.clear();
    }
  }
  V.cancelling = sh.cancel;
  {
    uint64_t done = sh.done, total = sh.total;
    int pct = total ? int(std::min<uint64_t>(100, done * 100 / total)) : -1;
    if (pct != V.pct) {
      V.pct = pct;
      V.dirty = true;
    }
  }
  bool regroup = false;
  if (sh.queue_gen != V.seen_queue_gen) {
    V.seen_queue_gen = sh.queue_gen;
    V.queue = sh.queue;
    V.interrupted = sh.interrupted;
    regroup = true;
  }
  if (V.phase != old_phase || V.install_appid != old_install) regroup = true;
  if (V.deleting != (sh.deleting != 0 || sh.req_uninstall != 0)) {
    V.deleting = !V.deleting;
    V.dirty = true;
  }
  if (V.seen_pc_gen != sh.pc_gen) {
    V.seen_pc_gen = sh.pc_gen;
    V.pc_name = sh.pc.name;
    V.pc_games = sh.pc_games;
    V.dirty = true;
  }
  if (V.seen_exe_gen != sh.exe_gen) {
    V.seen_exe_gen = sh.exe_gen;
    const bool open = V.settings && V.set_page == kPageExe && V.set_appid == sh.exe_for;
    const bool first = V.exe_for != sh.exe_for;
    std::string at = first ? exe_of(sh.exe_for) : std::string();
    if (open && !first) {
      const std::vector<SetRowRef> old = settings_rows(kPageExe);
      const SetRowRef& r = old[size_t(std::clamp(V.set_sel, 0, int(old.size()) - 1))];
      if (r.idx >= 0) at = V.exes[size_t(r.idx)];
    }
    V.exe_for = sh.exe_for;
    V.exes = sh.exes;
    V.exe_default = sh.exe_default;
    V.exe_failed = sh.exe_failed;
    if (open) {
      const std::vector<SetRowRef> now = settings_rows(kPageExe);
      V.set_sel = 0;
      for (size_t i = 1; i < now.size(); ++i)
        if (same_path(V.exes[size_t(now[i].idx)], at)) V.set_sel = int(i);
    }
    V.dirty = true;
  }
  bool store_new = !sh.store_ready.empty();
  for (StoreInfo& si : sh.store_ready) {
    if (!si.appid) V.store.clear();   // the language changed
    else V.store[si.appid] = static_cast<StoreInfo&&>(si);
  }
  sh.store_ready.clear();
  if (sh.collections_gen != V.seen_collections_gen) {
    V.seen_collections_gen = sh.collections_gen;
    V.collections = sh.collections;
    store_new = true;
  }
  if (sh.apps_gen != V.seen_apps_gen) {
    V.seen_apps_gen = sh.apps_gen;
    V.all = sh.apps;
    g_game_sup_cache.clear();
    build_groups();
    apply_group();
    regroup = false;
  } else if (store_new) {
    store_groups_changed();
  }
  if (regroup && g_groups[size_t(V.group)].kind == GroupKind::Downloads) apply_group();
  else if (regroup) V.grid_sig.clear();
  double t = now_s();
  for (CoverResult& r : sh.covers_ready) {
    CoverEntry& e = V.covers[r.appid];
    e.state = r.state;
    e.failed_at = t;
    e.used = ++V.use_clock;
    if (r.state == CoverState::Ok) {
      e.grid = static_cast<Pixels&&>(r.grid);
      e.big = static_cast<Pixels&&>(r.big);
      if (!e.grid.ok() || !e.big.ok()) e.state = CoverState::Missing;
    }
    V.dirty = true;
  }
  sh.covers_ready.clear();
  if (sh.hero_ready_appid) {
    if (sh.hero_ready_appid == V.detail_appid) {
      Rml::ReleaseTexture("hero:" + std::to_string(V.hero_serial));
      V.hero_serial++;
      V.hero_appid = sh.hero_ready_appid;
      V.hero = static_cast<Pixels&&>(sh.hero_ready);
      if (sh.hero_ready_state != CoverState::Ok) V.hero.reset();
      V.dirty = true;
    }
    sh.hero_ready.reset();
    sh.hero_ready_appid = 0;
  }
  {
    uint32_t hw = pick_screen() == Screen::Detail && V.hero_appid != V.detail_appid ? V.detail_appid : 0;
    if (hw != sh.hero_want) {
      sh.hero_want = hw;
      if (hw) sh.hero_taken = 0;
    }
  }
  ach_sync(sh, old_phase);
  sh.store_first = pick_screen() == Screen::Detail ? V.detail_appid : pick_screen() == Screen::Library ? V.sel_appid : 0;
  std::vector<uint32_t> want = wanted_covers(pick_screen());
  if (want != V.want_published) {
    V.want_published = want;
    sh.cover_want = want;
  }
}

enum class Key { A, B, X, Y, Plus, Minus, L, R, LR, ZL, ZR, UpDown, LeftRight };

std::string hint(Key key, const std::string& text, bool wide = false) {
  const char* label = "";
  uint32_t tap = 0;   // what touching the hint presses, 0 = nothing
  switch (key) {
    case Key::A: label = "A"; tap = kBtnA; break;
    case Key::B: label = "B"; tap = kBtnB; break;
    case Key::X: label = "X"; tap = kBtnX; break;
    case Key::Y: label = "Y"; tap = kBtnY; break;
    case Key::Plus: label = "+"; tap = kBtnPlus; break;
    case Key::Minus: label = "-"; tap = kBtnMinus; break;
    case Key::L: label = "L"; tap = kBtnL; break;
    case Key::R: label = "R"; tap = kBtnR; break;
    case Key::LR: label = "L R"; tap = kBtnR; break;
    case Key::ZL: label = "ZL"; tap = kBtnZL; break;
    case Key::ZR: label = "ZR"; tap = kBtnZR; break;
    case Key::UpDown: label = tr("btn.updown"); break;
    case Key::LeftRight: label = tr("btn.leftright"); tap = kBtnRight; break;
  }
  return "<div class=\"hint\" data-btn=\"" + std::to_string(tap) + "\"><span class=\"btn" + (wide ? " wide" : "") + "\">" +
         esc(label) + "</span>" + esc(text) + "</div>";
}

const char* net_status(const char*& cls) {
  cls = "busy";
  const char* net = tr("net.connecting");
  if (V.offline) {   // Offline Mode also sits in Phase::Library
    cls = "offline";
    return tr("net.offline");
  }
  switch (V.phase) {
    case Phase::Library:
    case Phase::Installing: cls = "online"; net = tr("net.online"); break;
    case Phase::FindingPc:
    case Phase::Connecting: net = V.apps.empty() ? tr("net.connecting") : tr("net.reconnecting"); break;
    case Phase::LoggingOn: net = tr("net.logging_on"); break;
    case Phase::FetchingLibrary: net = tr("net.reading_library"); break;
    case Phase::Qr: net = tr("net.waiting_login"); break;
    case Phase::Error: cls = "offline"; net = tr("net.offline"); break;
  }
  return net;
}

void update_status_bar(Shared& sh) {
  const char* cls;
  const char* net = net_status(cls);
  Rml::Element* e = el("net");
  set_class(e, "online", !std::strcmp(cls, "online"));
  set_class(e, "busy", !std::strcmp(cls, "busy"));
  set_class(e, "offline", !std::strcmp(cls, "offline"));
  set_text("net", net);
  std::string acct = V.account.empty() ? std::string(V.phase == Phase::Qr ? tr("user.not_connected") : "Steam")
                     : !V.persona.empty() ? V.persona : V.account;
  set_text("user", acct);
  set_class("user", "open", V.acct_open);
  set_class("avatar", "pic", V.avatar_small.ok());
  if (V.avatar_small.ok()) {
    set_rml("avatar", "<img src=\"avatar:" + std::to_string(V.avatar_serial) + "\"/>");
  } else {
    char a[2] = {V.account.empty() ? 'S' : char(std::toupper((unsigned char)V.account[0])), 0};
    set_text("avatar", a);
  }
  uint64_t fr = sh.sd_free, tot = sh.sd_total;
  set_text("sd", tot ? trf("sd.free", {fmt_size(fr)}) : "");
  char clock[8] = "";
  time_t now = time(nullptr);
  if (const struct tm* tm = localtime(&now)) std::snprintf(clock, sizeof clock, "%02d:%02d", tm->tm_hour, tm->tm_min);
  set_text("clock", clock);
}

std::string join_log() {
  std::string s;
  for (const std::string& l : V.log_tail) {
    s += l.size() > 150 ? l.substr(0, 150) : l;
    s += '\n';
  }
  return s;
}

void update_busy() {
  const bool pc = V.phase == Phase::FindingPc;
  const char* t = pc                            ? tr("busy.pc")
                  : V.upd != Upd::Off           ? tr("busy.update")
                  : V.phase == Phase::Connecting ? tr("busy.connecting")
                  : V.phase == Phase::LoggingOn ? tr("busy.logging_on")
                                                : tr("busy.reading");
  set_text("busy-title", t);
  set_text("busy-text", pc ? tr("busy.pc.text") : "");
  int k = int(now_s() * 3) % 3;
  set_class("dot0", "on", k == 0);
  set_class("dot1", "on", k == 1);
  set_class("dot2", "on", k == 2);
  set_text("busy-log", join_log());
}

void update_login() {
  if (V.qr_url != V.qr_text) {
    V.qr_text = V.qr_url;
    Rml::ReleaseTexture("qr:" + std::to_string(V.qr_serial));
    V.qr_serial++;
    if (V.qr_url.empty() || !qr_encode(V.qr_url, V.qr)) V.qr.size = 0;
    std::string img;
    if (V.qr.size > 0) {
      int n = V.qr.size + 8;
      int box = attr_int("qr-box", "data-size", 456, 64, 700);
      int scale = std::max(1, box / n), side = n * scale;
      // Whole pixels, so every module has the same size.
      char t[160];
      std::snprintf(t, sizeof t, "<img src=\"qr:%d\" style=\"width: %dpx; height: %dpx; margin-top: %dpx;\"/>", V.qr_serial, side,
                    side, 10 + std::max(0, (box - side) / 2));
      img = t;
    }
    set_rml("qr-box", img);
  }
  set_text("qr-url", V.qr_url);
  set_text("login-msg", V.message);
}

std::string card_rml(const AppEntry& a) {
  std::string s = "<div class=\"card\">";
  auto it = V.covers.find(a.appid);
  if (it != V.covers.end() && it->second.state == CoverState::Ok) {
    s += "<img src=\"cover:" + std::to_string(a.appid) + "\"/>";
  } else {
    s += "<div class=\"ph\" style=\"background-color: " + ph_colour(a.appid) + ";\">" + esc(a.name) + "</div>";
  }
  switch (dl_state(a.appid)) {
    case kDlRunning:
      s += "<div class=\"badge\" style=\"background-color: #3d8bfd; color: #ffffff;\">" + esc(tr("badge.downloading")) +
           (V.pct >= 0 ? " " + std::to_string(V.pct) + "%" : std::string()) + "</div>";
      break;
    case kDlQueued:
      s += "<div class=\"badge\" style=\"background-color: #8a8f98; color: #ffffff;\">" + esc(tr("badge.queued")) + "</div>";
      break;
    case kDlInterrupted:
      s += "<div class=\"badge\" style=\"background-color: #e0a030; color: #241a08;\">" + esc(tr("badge.interrupted")) + "</div>";
      break;
    default:
      if (a.installed && g_groups[size_t(V.group)].kind != GroupKind::Installed) s += "<div class=\"badge\">" + esc(tr("badge.installed")) + "</div>";
  }
  if (int mb = over_ram_mb(a.appid)) s += "<div class=\"badge ram\">" + esc(trf("badge.ram", {ram_text(mb)})) + "</div>";
  if (a.size && order_now() == "size") s += "<div class=\"badge size\">" + esc(a.size >> 30 ? std::to_string((a.size + (1u << 29)) >> 30) + " GB" : fmt_size(a.size)) + "</div>";
  s += "<div class=\"ring\"></div></div>";
  return s;
}

std::string group_label() {
  std::string g = g_groups[size_t(V.group)].name;
  if (V.filters.size() == 1) {
    for (const FilterRow& r : g_filter_rows)
      if (r.kind == FilterRow::Tag && r.id == V.filters[0]) g += "  ·  " + r.label;
  } else if (!V.filters.empty()) {
    g += "  ·  " + trf("filter.count", {std::to_string(V.filters.size())});
  }
  if (!V.search.empty()) g += "  ·  \"" + V.search + "\"";
  return g;
}

void update_filter_panel() {
  set_class("filter", "show", V.filter_open);
  if (!V.filter_open || !el("filter-rows")) return;
  const int n = int(g_filter_rows.size());
  V.filter_sel = std::clamp(V.filter_sel, 0, n - 1);
  const int shown = std::min(n, V.filter_shown);
  if (V.filter_sel < V.filter_top + 1) V.filter_top = std::max(0, V.filter_sel - 1);
  if (V.filter_sel >= V.filter_top + shown) V.filter_top = V.filter_sel - shown + 1;
  V.filter_top = std::clamp(V.filter_top, 0, std::max(0, n - shown));
  std::string rml;
  for (int i = V.filter_top; i < V.filter_top + shown; i++) {
    const FilterRow& r = g_filter_rows[size_t(i)];
    std::string cls = "filter-row";
    if (i == V.filter_sel) cls += " sel";
    if (r.kind == FilterRow::Header) {
      rml += "<div class=\"filter-row head\">" + esc(r.label) + "</div>";
      continue;
    }
    if (r.kind == FilterRow::Clear) {
      cls += " act";
      if (V.filters.empty()) cls += " off";
      const std::string label = V.filters.empty() ? std::string(tr("filter.clear_none"))
                                                  : trf("filter.clear", {std::to_string(V.filters.size())});
      rml += "<div class=\"" + cls + "\"><span class=\"check\"></span><span class=\"label\">" + esc(label) + "</span></div>";
      continue;
    }
    const bool order = r.kind == FilterRow::Order, radio = order || r.kind == FilterRow::Group;
    const bool on = order ? r.id == order_now() : radio ? r.id == V.group_name : filter_on(r.id);
    if (radio) cls += " radio";
    if (on) cls += " on";
    if (!r.count && !on && !order) cls += " off";
    // No glyph, the console's font might lack it.
    rml += "<div class=\"" + cls + "\"><span class=\"check\"><span class=\"tick\"></span></span><span class=\"label\">" +
           esc(r.label) + "</span><span class=\"count\">" + (order ? "" : std::to_string(r.count)) + "</span></div>";
  }
  set_rml("filter-rows", rml);
  set_text("filter-more", V.filter_top + shown < n ? trf("filter.more", {std::to_string(n - V.filter_top - shown)}) : "");
}

struct AcctRow {
  enum Kind { Switch, Mode, Logout, Account, Add } kind;
  std::string account;
};

std::vector<AcctRow> acct_rows() {
  std::vector<AcctRow> v;
  if (V.acct_page == 0) {
    v.push_back({AcctRow::Switch, ""});
    v.push_back({AcctRow::Mode, ""});
    if (!V.account.empty()) v.push_back({AcctRow::Logout, ""});
    return v;
  }
  for (const std::string& a : V.saved_accounts) v.push_back({AcctRow::Account, a});
  v.push_back({AcctRow::Add, ""});
  return v;
}

bool acct_allowed() { return !V.switching && pick_screen() != Screen::None; }

// The error screen counts when Offline Mode failed to start.
bool acct_is_offline() { return V.offline || (V.phase == Phase::Error && g_offline_start); }

void acct_open_menu() {
  V.acct_open = true;
  V.acct_confirm = false;
  V.acct_page = V.account.empty() ? 1 : 0;
  V.acct_sel = 0;
  if (V.acct_page == 1)
    for (size_t i = 0; i < V.saved_accounts.size(); i++)
      if (V.saved_accounts[i] != V.account) {
        V.acct_sel = int(i);
        break;
      }
  V.filter_open = false;
  V.dirty = true;
}

// Needs sh.mu.
void acct_request(Shared& sh, int req, const std::string& account) {
  sh.req_session = req;
  sh.req_account = account;
  if (sh.phase == Phase::Installing) sh.cancel = true;
  sh.leave = true;
  sh.gen++;
  V.acct_open = V.acct_confirm = false;
  V.switching = true;
  V.pending_log = "ui: account: request " + std::to_string(req) + (account.empty() ? "" : " (" + account + ")");
  V.dirty = true;
}

void acct_activate(Shared& sh) {
  const std::vector<AcctRow> rows = acct_rows();
  if (rows.empty()) return;
  const AcctRow r = rows[size_t(std::clamp(V.acct_sel, 0, int(rows.size()) - 1))];
  switch (r.kind) {
    case AcctRow::Switch:
      V.acct_page = 1;
      V.acct_sel = 0;
      for (size_t i = 0; i < V.saved_accounts.size(); i++)
        if (V.saved_accounts[i] != V.account) {
          V.acct_sel = int(i);
          break;
        }
      V.acct_confirm = false;
      break;
    case AcctRow::Mode: {
      const bool on = !acct_is_offline();
      if (sg_offline_mode() != on && !sg_set_offline_mode(on)) {
        toast_error(trf("err.save_failed", {SG_SETTINGS_FILE}));
        break;
      }
      g_offline_start = on;
      sh.message = tr(on ? "offline.entering" : "acct.going_online");
      sh.message_error = false;
      acct_request(sh, Shared::kSessMode, "");
      break;
    }
    case AcctRow::Logout:
      if (!V.acct_confirm) {
        V.acct_confirm = true;
        break;
      }
      acct_request(sh, Shared::kSessLogout, "");
      break;
    case AcctRow::Account:
      if (r.account == V.account && !V.offline) break;
      acct_request(sh, Shared::kSessSwitch, r.account);
      break;
    case AcctRow::Add:
      acct_request(sh, Shared::kSessAdd, "");
      break;
  }
  V.dirty = true;
}

void acct_input(Shared& sh, uint32_t down, uint32_t rep) {
  const int n = int(acct_rows().size());
  if (down & (kBtnB | kBtnZL)) {
    if (V.acct_confirm) V.acct_confirm = false;
    else if (V.acct_page == 1 && !V.account.empty() && !(down & kBtnZL)) {
      V.acct_page = 0;
      V.acct_sel = 0;
    } else V.acct_open = false;
    V.dirty = true;
    return;
  }
  if (n && (rep & (kBtnUp | kBtnDown))) {
    V.acct_sel = (V.acct_sel + ((rep & kBtnUp) ? n - 1 : 1)) % n;
    V.acct_confirm = false;
    V.dirty = true;
  }
  if (down & kBtnA) acct_activate(sh);
}

void update_account_menu() {
  set_class("acct", "show", V.acct_open);
  if (!V.acct_open || !el("acct-rows")) return;
  const std::vector<AcctRow> rows = acct_rows();
  V.acct_sel = std::clamp(V.acct_sel, 0, std::max(0, int(rows.size()) - 1));
  if (V.avatar_big.ok()) {
    set_rml("acct-avatar", "<img src=\"avatarbig:" + std::to_string(V.avatar_serial) + "\"/>");
  } else {
    char a[2] = {V.account.empty() ? 'S' : char(std::toupper((unsigned char)V.account[0])), 0};
    set_text("acct-avatar", a);
  }
  set_class("acct-avatar", "pic", V.avatar_big.ok());
  set_text("acct-name", V.account.empty() ? std::string(tr("acct.no_account")) : !V.persona.empty() ? V.persona : V.account);
  std::string sub;
  const char* cls;
  if (!V.account.empty()) sub = V.account + "  ·  " + net_status(cls);
  if (V.acct_page == 1) sub = tr("acct.accounts");
  set_text("acct-sub", sub);
  std::string rml;
  for (size_t i = 0; i < rows.size(); i++) {
    const AcctRow& r = rows[i];
    std::string cls = "acct-row";
    if (int(i) == V.acct_sel) cls += " sel";
    std::string label, note;
    switch (r.kind) {
      case AcctRow::Switch: label = tr("acct.switch"); cls += " link"; break;
      case AcctRow::Mode: label = tr(acct_is_offline() ? "acct.go_online" : "acct.go_offline"); break;
      case AcctRow::Logout:
        label = V.acct_confirm ? trf("acct.logout_confirm", {V.account}) : std::string(tr("acct.logout"));
        cls += V.acct_confirm ? " confirm" : " danger";
        break;
      case AcctRow::Account:
        label = r.account;
        if (r.account == V.account) {
          note = tr("acct.current");
          cls += " cur";
        }
        break;
      case AcctRow::Add: label = tr("acct.add"); cls += " act"; break;
    }
    rml += "<div class=\"" + cls + "\"><span class=\"label\">" + esc(label) + "</span>" +
           (note.empty() ? "" : "<span class=\"note\">" + esc(note) + "</span>") + "</div>";
  }
  set_rml("acct-rows", rml);
}

void interrupt_motion();
constexpr double kSaveGuard = 0.6;   // seconds
bool save_open() {
  const Screen s = pick_screen();
  return !V.saves.empty() && !V.starting && !V.acct_open && el("save-rows") &&
         (s == Screen::Library || s == Screen::Detail || s == Screen::Settings || s == Screen::Ach);
}
std::string save_side(uint64_t when, uint64_t size) {
  if (!when && !size) return tr("save.none");
  std::string s;
  const time_t t = time_t(when);
  char b[48] = "", c[16] = "";
  if (const struct tm* tm = when ? localtime(&t) : nullptr) {
    if (std::strftime(b, sizeof b, tr("fmt.date"), tm) && std::strftime(c, sizeof c, "%H:%M", tm)) s = std::string(b) + " " + c + "  ·  ";
  }
  return s + fmt_size(size);
}
constexpr double kUpdateWait = 6.0;   // seconds
bool upd_open() { return V.upd == Upd::Ask || V.upd == Upd::Working || V.upd == Upd::Failed || V.upd >= Upd::Plugin; }
void upd_set(Upd to) {
  if (V.upd == to) return;
  V.upd = to;
  V.upd_t = now_s();
  V.dirty = true;
}
void upd_leave(Shared& sh) {
  upd_set(Upd::Off);
  set_class("upd", "show", false);
  set_class("upd", "small", false);
  sh.hold_login = false;
}
bool popup_allowed() {
  return !V.offline && !V.starting && !V.acct_open && !V.filter_open && !save_open() && pick_screen() == Screen::Library && el("upd-title");
}
void offer_session_plugin() {
  if (session_plugin_state() != SessionPlugin::Ask || !popup_allowed()) return;
  upd_set(Upd::Plugin);
  interrupt_motion();
}
void update_leaving_popup(Shared& sh) {
  if (!V.leaving) V.leaving_hidden = false;
  if (V.upd == Upd::Off && V.leaving && !V.leaving_hidden && popup_allowed()) {
    upd_set(Upd::Saving);
    interrupt_motion();
  }
  if (V.upd != Upd::Saving) return;
  if (!V.leaving) return upd_leave(sh);
  const AppEntry* a = find_app(V.leaving);
  set_class("upd", "show", true);
  set_class("upd-bar", "show", false);
  set_text("upd-title", tr("save.leaving.title"));
  set_text("upd-ver", a ? a->name : std::to_string(V.leaving));
  set_text("upd-text", tr("save.leaving.text"));
  set_text("upd-size", "");
}
void draw_plugin_popup() {
  set_class("upd", "show", true);
  set_class("upd-bar", "show", false);
  set_text("upd-title", tr("plugin.title"));
  set_text("upd-ver", tr("plugin.optional"));
  set_text("upd-text", tr("desc.session_plugin"));
  set_text("upd-size", tr("plugin.note"));
}
struct Recommend {
  uint32_t appid = 0;
  std::vector<Module> mods;        // looked for
  std::vector<std::string> found;
  double t = 0;
  bool skip = false;
} g_rec;
void recommend_done() {
  std::vector<std::string> seen = module_ids(g_scanned.get(g_rec.appid));
  for (const Module& m : g_rec.mods) seen.push_back(m.id);
  g_scanned.set(g_rec.appid, module_list(module_ids(module_list(seen))));
}
void draw_module_popup() {
  std::string names;
  uint64_t size = 0;
  for (const Module& m : g_rec.mods) {
    if (std::find(g_rec.found.begin(), g_rec.found.end(), m.id) == g_rec.found.end()) continue;
    names += (names.empty() ? "" : ", ") + m.name;
    if (!module_installed(m.id)) size += m.size;
  }
  set_class("upd", "show", true);
  set_class("upd", "small", true);
  set_class("upd-bar", "show", false);
  set_text("upd-title", tr("module.ask.title"));
  set_text("upd-ver", names);
  set_text("upd-size", size ? trf("upd.size", {update_mb(size)}) : "");
}
void update_plugin_start() {
  if (!V.plugin_starting) return;
  const PluginStart r = session_plugin_launch_poll();
  if (r == PluginStart::Working) return;
  V.plugin_starting = false;
  logf("ui: session plugin: %s (%s)", r == PluginStart::Running ? "running" : "did not start", session_plugin_detail().c_str());
  toast_info(r == PluginStart::Running ? tr("plugin.running") : tr("plugin.installed"));
}
void update_start_update(Shared& sh) {
  update_leaving_popup(sh);
  if (V.upd == Upd::Saving) return;
  if (V.upd == Upd::Off) offer_session_plugin();
  if (V.upd == Upd::Plugin) return draw_plugin_popup();
  if (V.upd == Upd::Module) return draw_module_popup();
  if (V.upd == Upd::Off) return;
  const UpdateStatus u = update_status();
  if (V.upd == Upd::Checking) {
    if (V.phase == Phase::FindingPc) V.upd_t = now_s();
    if (u.state == UpdateStatus::Available) {
      upd_set(Upd::Ask);
      interrupt_motion();
    } else if (u.state == UpdateStatus::UpToDate || u.state == UpdateStatus::Failed) {
      upd_leave(sh);
    } else if (now_s() - V.upd_t > kUpdateWait) {
      logf("ui: the update check took too long; going on to the sign-in");
      upd_leave(sh);
    }
  } else if (V.upd == Upd::Working) {
    if (u.state == UpdateStatus::Failed) {
      upd_set(Upd::Failed);
    } else if ((u.state == UpdateStatus::Done || u.state == UpdateStatus::UpToDate) && !update_running()) {
      if (u.restart_needed) {
        V.restart_req = true;
      } else {
        toast_info(trf("row.update.done", {u.installed}));
        upd_leave(sh);
      }
    }
  }
  const bool open = upd_open();
  set_class("upd", "show", open);
  if (!open) return;
  if (u.gen != V.update_gen) {
    V.update_gen = u.gen;
    V.dirty = true;
  }
  const bool working = V.upd == Upd::Working, bar = working && u.state == UpdateStatus::Working;
  set_text("upd-title", tr(V.upd == Upd::Ask ? "upd.title.ask" : V.upd == Upd::Failed ? "upd.title.failed"
                           : u.state == UpdateStatus::Done ? "upd.title.restart" : "upd.title.working"));
  set_text("upd-ver", bar ? trf("row.update.working", {std::to_string(u.step), std::to_string(u.steps), update_pct(u)})
                          : u.latest.empty() || u.latest == u.installed ? trf("upd.version", {u.installed})
                                                                       : trf("meta.update.available", {u.installed, u.latest}));
  set_rml("upd-text", working ? update_row_meta() : V.upd == Upd::Failed ? update_row_meta() : esc(u.notes));
  set_text("upd-size", V.upd == Upd::Ask ? trf("upd.size", {update_mb(u.bytes)}) : std::string());
  set_class("upd-bar", "show", working);
  if (working) set_bar("upd-fill", u.state == UpdateStatus::Done ? 100.0 : bar && u.total ? std::min(100.0, double(u.done) * 100.0 / double(u.total)) : 0.0);
}
// Needs sh.mu.
void upd_input(Shared& sh, uint32_t down) {
  if (V.upd == Upd::Working || now_s() - V.upd_t < kSaveGuard) return;   // meant for the previous screen
  if (V.upd == Upd::Plugin) {
    if (!(down & (kBtnA | kBtnB))) return;
    upd_leave(sh);
    choose_session_plugin((down & kBtnB) == 0);
  } else if (V.upd == Upd::Module) {
    if (!(down & (kBtnA | kBtnB))) return;
    const bool yes = (down & kBtnB) == 0;
    upd_leave(sh);
    if (yes) modules_turn_on(g_rec.appid, g_rec.found, g_rec.mods);
    recommend_done();
    V.pending_log = "ui: modules " + std::to_string(g_rec.appid) + ": " + module_list(g_rec.found) + (yes ? ": turn on" : ": play without");
    V.launch_req = g_rec.appid;
    V.play_unsynced = true;   // the saves were just compared
  } else if (V.upd == Upd::Saving) {
    if (!(down & (kBtnA | kBtnB))) return;
    V.leaving_hidden = true;
    if (down & kBtnB) sh.save_leaving_stop = sh.save_leaving != 0;
    V.pending_log = (down & kBtnB) ? "ui: saves after the game: cancel" : "ui: saves after the game: hide";
    upd_leave(sh);
  } else if (down & kBtnB) {
    V.pending_log = "ui: update: not now";
    upd_leave(sh);
  } else if ((down & kBtnA) && !update_running()) {
    V.pending_log = "ui: update: install";
    upd_set(Upd::Working);
    update_apply();
  }
}

void update_save_question() {
  const bool open = save_open();
  set_class("save", "show", open);
  if (!open) {
    if (V.saves.empty()) V.save_shown = 0;
    return;
  }
  const SaveConflict& c = V.saves.front();
  if (V.save_shown != c.appid) {
    V.save_shown = c.appid;
    V.save_sel = 2;
    V.save_t = now_s();
    interrupt_motion();
  }
  const AppEntry* a = find_app(c.appid);
  set_text("save-game", a ? a->name : std::to_string(c.appid));
  set_text("save-note", c.foreign ? tr("save.note_account") : tr("save.note"));
  const std::string label[] = {tr("save.local"), tr("save.cloud"), tr("save.later")};
  const std::string note[] = {save_side(c.local_time, c.local_size), save_side(c.cloud_time, c.cloud_size), ""};
  std::string rml;
  for (int i = 0; i < 3; i++)
    rml += std::string("<div class=\"save-row") + (i == V.save_sel ? " sel" : "") + "\"><span class=\"label\">" + esc(label[i]) +
           "</span>" + (note[i].empty() ? "" : "<span class=\"note\">" + esc(note[i]) + "</span>") + "</div>";
  set_rml("save-rows", rml);
}
// Needs sh.mu.
void save_input(Shared& sh, uint32_t down, uint32_t rep) {
  if (V.save_shown != V.saves.front().appid || now_s() - V.save_t < kSaveGuard) return;
  if (rep & (kBtnUp | kBtnDown)) {
    V.save_sel = (V.save_sel + ((rep & kBtnUp) ? 2 : 1)) % 3;
    V.dirty = true;
  }
  if (!(down & (kBtnA | kBtnB))) return;
  const uint32_t id = V.save_shown;
  const int pick = (down & kBtnB) ? 2 : V.save_sel;
  if (pick < 2) sh.save_answers.push_back({id, pick == 1});
  for (auto* v : {&sh.save_conflicts, &V.saves})
    v->erase(std::remove_if(v->begin(), v->end(), [&](const SaveConflict& c) { return c.appid == id; }), v->end());
  if (V.save_play == id) {
    V.launch_req = id;
    V.play_unsynced = pick == 2;
  }
  V.save_play = V.save_shown = 0;
  V.pending_log = "ui: saves " + std::to_string(id) + ": " + (pick == 0 ? "keep this console's" : pick == 1 ? "keep the cloud's" : "decide later");
  sh.gen++;
  V.dirty = true;
}

void filter_move(int d) {
  int i = V.filter_sel + d;
  while (i >= 0 && i < int(g_filter_rows.size()) && g_filter_rows[size_t(i)].kind == FilterRow::Header) i += d;
  if (i >= 0 && i < int(g_filter_rows.size())) V.filter_sel = i;
  V.dirty = true;
}

void set_group(int i) {
  V.group = i;
  V.group_name = g_groups[size_t(i)].id;
  apply_group();
}

void filter_activate(int i) {
  if (i < 0 || i >= int(g_filter_rows.size())) return;
  const FilterRow& r = g_filter_rows[size_t(i)];
  if (r.kind == FilterRow::Clear) {
    if (V.filters.empty()) return;
    V.filters.clear();
  } else if (r.kind == FilterRow::Tag) {
    auto it = std::find(V.filters.begin(), V.filters.end(), r.id);
    if (it != V.filters.end()) V.filters.erase(it);
    else V.filters.push_back(r.id);
  } else if (r.kind == FilterRow::Group) {
    for (size_t k = 0; k < g_groups.size(); k++)
      if (g_groups[k].id == r.id) return set_group(int(k));
  } else if (r.kind == FilterRow::Order) {
    V.order = r.id;
    V.sel_appid = 0;   // show the start of the new order
    if (!set_setting("library_order", V.order)) toast_error(trf("err.save_failed", {SG_SETTINGS_FILE}));
  } else {
    return;
  }
  filters_changed();
}

float row_pitch(const char* id, float def) {
  Rml::Element* e = el(id);
  if (e && e->GetNumChildren() > 0) {
    float h = e->GetChild(0)->GetBox().GetSize(Rml::BoxArea::Margin).y;
    if (h >= 8) return h;
  }
  return def;
}

// Moving "top" skips the relayout that a margin change needs on every frame.
void set_shift(const char* id, int px) {
  Rml::Element* e = el(id);
  if (!e) return;
  if (e->GetComputedValues().position() != Rml::Style::Position::Static) {
    if (!e->HasAttribute("data-base-top")) {
      const Rml::Style::LengthPercentageAuto top = e->GetComputedValues().top();
      e->SetAttribute("data-base-top", top.type == Rml::Style::LengthPercentageAuto::Length ? std::to_string(top.value) : "x");
    }
    const std::string base = e->GetAttribute<Rml::String>("data-base-top", "x");
    if (base != "x") {
      e->SetProperty(Rml::PropertyId::Top, Rml::Property(std::strtof(base.c_str(), nullptr) - float(px), Rml::Unit::PX));
      return;
    }
  }
  e->SetProperty("margin-top", std::to_string(-px) + "px");
}

void lib_keep_sel() {
  const int n = int(V.apps.size());
  if (!n) return;
  const int row = std::clamp(V.sel / V.cols, V.top_row, V.top_row + V.rows - 1);
  const int sel = std::min(n - 1, row * V.cols + V.sel % V.cols);
  if (sel != V.sel) {
    V.sel = sel;
    V.dirty = true;
  }
}

void set_keep_sel(int n) {
  const int sel = std::clamp(V.set_sel, V.set_top, std::min(n - 1, V.set_top + V.set_shown - 1));
  if (sel != V.set_sel) {
    V.set_sel = sel;
    V.set_confirm = false;
  }
}

void update_library() {
  int n = int(V.apps.size());
  set_class("empty", "show", n == 0 && V.phase == Phase::Library);
  set_text("empty", !V.search.empty() ? trf("search.none", {V.search})
                    : !V.filters.empty() ? std::string(tr("filter.none"))
                                         : g_groups[size_t(V.group)].empty);
  update_filter_panel();
  if (V.sel >= n) V.sel = n ? n - 1 : 0;
  const int total = n ? (n - 1) / V.cols + 1 : 0, max_top = std::max(0, total - V.rows);
  int row = V.sel / V.cols;
  if (!V.lib_sc.coasting()) {
    if (row < V.top_row) V.top_row = row;
    if (row >= V.top_row + V.rows) V.top_row = row - V.rows + 1;
  }
  V.top_row = std::clamp(V.top_row, 0, max_top);
  if (V.lib_smooth) {
    const int before = V.top_row;
    V.moving |= V.lib_sc.step(V.top_row, max_top, now_s());
    if (V.top_row != before) lib_keep_sel();
  } else {
    V.lib_sc.settle(V.top_row);
  }
  const double view = std::floor(V.lib_sc.pos);
  const int off = int(std::lround((V.lib_sc.pos - view) * double(row_pitch("grid", 260))));
  V.lib_view = int(view);
  V.lib_built = V.rows + (off > 0 ? 1 : 0);
  if (off != V.lib_off) {
    V.lib_off = off;
    set_shift("grid", off);
  }
  int first, last;
  window_range(first, last);
  std::string sig = std::to_string(V.lib_view) + "+" + std::to_string(V.lib_built) + "/" + std::to_string(n);
  for (int i = first; i < last; i++) {
    const AppEntry& a = V.apps[size_t(i)];
    auto it = V.covers.find(a.appid);
    bool cov = it != V.covers.end() && it->second.state == CoverState::Ok;
    if (it != V.covers.end()) it->second.used = ++V.use_clock;
    int st = dl_state(a.appid);
    sig += "," + std::to_string(a.appid) + (cov ? "c" : "") + (a.installed ? "i" : "") + "d" + std::to_string(st) +
           "r" + std::to_string(over_ram_mb(a.appid));
    if (st == kDlRunning) sig += "p" + std::to_string(V.pct);
  }
  if (sig != V.grid_sig) {
    V.grid_sig = sig;
    std::string rml;
    for (int i = first; i < last; i++) rml += card_rml(V.apps[size_t(i)]);
    set_rml("grid", rml);
    V.shown_sel = -1;
  }
  if (V.shown_sel != V.sel) {
    V.shown_sel = V.sel;
    if (Rml::Element* g = el("grid"))
      for (int i = 0; i < g->GetNumChildren(); i++) set_class(g->GetChild(i), "sel", first + i == V.sel);
  }
  if (n) {
    const AppEntry& a = V.apps[size_t(V.sel)];
    V.sel_appid = a.appid;
    set_text("sel-name", a.name);
    std::string meta;
    if (const StoreInfo* si = store_of(a.appid); si && !si->genres.empty())
      for (size_t i = 0; i < si->genres.size() && i < 3; i++) meta += (i ? ", " : "") + si->genres[i];
    else
      meta = type_label(a.type);
    if (a.installed && g_groups[size_t(V.group)].kind != GroupKind::Installed) meta += std::string("  ·  ") + tr("lib.installed");
    if (int mb = over_ram_mb(a.appid)) meta += "  ·  " + trf("lib.ram", {ram_text(mb)});
    set_text("sel-meta", meta);
    set_text("sel-count", group_label() + "  ·  " + std::to_string(V.sel + 1) + " / " + std::to_string(n));
  } else {
    set_text("sel-name", "");
    set_text("sel-meta", "");
    set_text("sel-count", group_label());
  }
}

void update_detail(Shared& sh) {
  uint32_t appid = V.detail_appid;
  const AppEntry* a = find_app(appid);
  const int st = dl_state(appid);
  const bool cur = st == kDlRunning;
  std::string name = a ? a->name : cur ? V.install_name : "app " + std::to_string(appid);
  auto it = V.covers.find(appid);
  if (it != V.covers.end() && it->second.state == CoverState::Ok) {
    it->second.used = ++V.use_clock;
    set_rml("d-cover", "<img src=\"coverbig:" + std::to_string(appid) + "\"/>");
  } else {
    set_rml("d-cover", "<div class=\"ph\" style=\"background-color: " + ph_colour(appid) + ";\">" + esc(name) + "</div>");
  }
  set_rml("bg", V.hero_appid == appid && V.hero.ok() ? "<img src=\"hero:" + std::to_string(V.hero_serial) + "\"/>" : "");
  set_text("d-name", name);
  bool inst = a && a->installed;
  std::string meta = inst ? "<span class=\"pill ok\">" + esc(a->remote ? tr("detail.pc_play") : tr("detail.installed")) + "</span>"
                          : "<span class=\"pill\">" + esc(tr("detail.not_installed")) + "</span>";
  if (on_pc(appid) && (!inst || a->remote)) meta += "<span class=\"pill\">" + esc(trf("detail.on_pc", {args_short(V.pc_name, 20)})) + "</span>";
  const StoreInfo* si = store_of(appid);
  if (si && !si->genres.empty())
    for (size_t i = 0; i < si->genres.size() && i < 3; i++) meta += "<span class=\"pill\">" + esc(si->genres[i]) + "</span>";
  else
    meta += std::string("<span class=\"pill\">") + esc(type_label(a ? a->type : "game")) + "</span>";
  const int over = over_ram_mb(appid);
  if (si && si->ram_mb > 0)
    meta += std::string("<span class=\"pill") + (over ? " warn" : "") + "\">" + esc(trf("detail.min_ram", {ram_text(si->ram_mb)})) +
            "</span>";
  if (game_has_own(appid)) meta += "<span class=\"pill\">" + esc(tr("detail.own_settings")) + "</span>";
  if (!args_of(appid).empty()) meta += "<span class=\"pill\">" + esc(trf("detail.args", {args_short(args_of(appid), 36)})) + "</span>";
  if (!exe_of(appid).empty()) meta += "<span class=\"pill\">" + esc(trf("detail.exe", {path_short(exe_of(appid), 36)})) + "</span>";
  if (const Language* gl = i18n_by_steam(game_lang_forced(appid)))
    meta += "<span class=\"pill\">" + esc(trf("detail.language", {gl->native})) + "</span>";
  set_rml("d-meta", meta);
  std::string state;
  if (cur) state = tr("state.downloading");
  else if (V.deleting) state = tr("state.deleting");
  else if (V.confirm_delete == appid)
    state = trf("state.confirm_delete", {name});
  else if (st == kDlQueued) {
    int pos = 1 + int(std::find(V.queue.begin(), V.queue.end(), appid) - V.queue.begin());
    state = trf("state.queued", {std::to_string(pos)});
  } else if (st == kDlInterrupted && !inst)
    state = tr("state.interrupted");
  else if (st == kDlInterrupted)
    state = tr("state.interrupted_update");
  if (over && !cur && !V.deleting && V.confirm_delete != appid)
    state += (state.empty() ? "" : " ") + trf("state.ram_warning", {ram_text(over), std::to_string(ram_warn_gb())});
  set_text("d-state", state);

  set_class("progress", "show", cur);
  if (cur) {
    uint64_t done = sh.done, total = sh.total;
    double t = now_s();
    if (V.prog_t && t - V.prog_t < 0.25 && t >= V.prog_t) return;
    V.prog_t = t;
    if (!total) {   // the first sample is only the base
      V.speed_t = 0;
      V.speed = 0;
    } else if (!V.speed_t || done < V.speed_bytes) {
      V.speed_t = t;
      V.speed_bytes = done;
    } else if (t - V.speed_t >= 1.0) {
      V.speed = double(done - V.speed_bytes) / (t - V.speed_t);
      V.speed_t = t;
      V.speed_bytes = done;
    }
    double pct = total ? std::min(100.0, double(done) * 100.0 / double(total)) : 0.0;
    set_bar("bar-fill", pct);
    std::string p;
    if (V.cancelling) {
      p = tr("progress.cancelling");
    } else if (!total) {
      p = tr("progress.preparing");
    } else {
      char t1[32];
      std::snprintf(t1, sizeof t1, "%d%%", int(pct));
      p = std::string(t1) + "  ·  " + trf("progress.of", {fmt_size(done), fmt_size(total)});
      if (V.speed > 0) {
        p += "  ·  " + fmt_size(uint64_t(V.speed)) + "/s";
        if (total > done) p += "  ·  " + fmt_eta(double(total - done) / V.speed);
      }
    }
    set_text("p-text", p);
  } else {
    V.speed_t = 0;
    V.speed = 0;
    V.prog_t = 0;
  }
}

// Titles can't be selected.
bool ach_selectable(int i) { return i >= 0 && i < int(V.ach_rows.size()) && V.ach_rows[size_t(i)] >= 0; }

void ach_keep_sel() {
  int best = -1;
  for (int i = V.ach_top; i < V.ach_top + V.ach_shown; i++) {
    if (!ach_selectable(i)) continue;
    if (i == V.ach_top && i > 0 && !ach_selectable(i - 1)) continue;   // it would bring its title back
    if (best < 0 || std::abs(i - V.ach_sel) < std::abs(best - V.ach_sel)) best = i;
  }
  if (best >= 0 && best != V.ach_sel) {
    V.ach_sel = best;
    V.dirty = true;
  }
}

std::string ach_row_rml(int k) {
  const int n = int(V.ach.items.size());
  if (k < 0)
    return "<div class=\"ach-row head\">" +
           esc(k == -1 ? trf("ach.unlocked", {std::to_string(V.ach.unlocked)}) : trf("ach.locked", {std::to_string(n - V.ach.unlocked)})) + "</div>";
  if (k >= n) return "";
  const AchItem& a = V.ach.items[size_t(k)];
  const bool secret = a.hidden && !a.unlocked;   // ach_build left it without name, text and icon
  auto it = V.ach_icons.find(a.icon);
  const bool pic = it != V.ach_icons.end() && it->second.state == AchIconState::Ok;
  std::string date;
  if (a.unlocked && a.when) {
    char t[48] = "";
    const time_t when = time_t(a.when);
    if (const struct tm* tm = localtime(&when)) {
      if (!std::strftime(t, sizeof t, tr("fmt.date"), tm)) t[0] = 0;
    }
    date = t;
  }
  return std::string("<div class=\"ach-row") + (a.unlocked ? "" : " locked") + "\"><div class=\"ach-icon" +
         (pic ? "\"><img src=\"ach:" + a.icon + "\"/>" : " none\"><div class=\"ach-none\"></div>") + "</div><div class=\"ach-name\">" +
         esc(secret ? std::string(tr("ach.hidden")) : a.name) + "</div><div class=\"ach-desc\">" +
         esc(secret ? std::string(tr("ach.hidden.desc")) : a.desc) +
         "</div><div class=\"ach-date\">" + esc(date) + "</div></div>";
}

void update_ach() {
  const AppEntry* app = find_app(V.detail_appid);
  const int n = int(V.ach_rows.size());
  const bool have = V.ach.appid != 0;
  std::string path = app ? app->name : "app " + std::to_string(V.detail_appid);
  if (have && V.ach.cached) path += std::string("  ·  ") + tr("ach.saved");
  set_text("ach-path", path);
  set_text("ach-count", V.ach.items.empty() ? "" : std::to_string(V.ach.unlocked) + " / " + std::to_string(V.ach.items.size()));
  set_class("ach-count", "show", !V.ach.items.empty());
  std::string msg;
  if (!have || (V.ach_loading && !n)) msg = tr("ach.loading");
  else if (V.ach.state == AchState::NoCache) msg = V.offline ? tr("ach.offline") : tr("ach.wait_download");
  else if (V.ach.state == AchState::Refused) msg = tr("ach.refused");
  else if (V.ach.state == AchState::Failed) msg = tr("ach.failed");
  else if (!n) msg = tr("ach.empty");
  set_text("ach-msg", msg);

  if (n && !ach_selectable(V.ach_sel)) V.ach_sel = ach_selectable(V.ach_sel + 1) ? V.ach_sel + 1 : std::min(1, n - 1);
  const int max_top = std::max(0, n - V.ach_shown);
  if (!V.ach_sc.coasting() && n) {
    const int first = V.ach_sel > 0 && !ach_selectable(V.ach_sel - 1) ? V.ach_sel - 1 : V.ach_sel;
    if (first < V.ach_top) V.ach_top = first;
    if (V.ach_sel >= V.ach_top + V.ach_shown) V.ach_top = V.ach_sel - V.ach_shown + 1;
  }
  V.ach_top = std::clamp(V.ach_top, 0, max_top);
  if (V.ach_smooth) {
    const int before = V.ach_top;
    V.moving |= V.ach_sc.step(V.ach_top, max_top, now_s());
    if (V.ach_top != before) ach_keep_sel();
  } else {
    V.ach_sc.settle(V.ach_top);
  }
  const double view = std::floor(V.ach_sc.pos);
  const int off = int(std::lround((V.ach_sc.pos - view) * double(row_pitch("ach-rows", 72))));
  V.ach_view = int(view);
  V.ach_built = V.ach_shown + (off > 0 ? 1 : 0);
  if (off != V.ach_off) {
    V.ach_off = off;
    set_shift("ach-rows", off);
  }
  const int last = std::min(n, V.ach_view + V.ach_built);
  std::string sig = std::to_string(V.ach_view) + "+" + std::to_string(last);
  for (int i = V.ach_view; i < last; i++) {
    const int k = V.ach_rows[size_t(i)];
    if (k < 0 || k >= int(V.ach.items.size())) continue;
    auto it = V.ach_icons.find(V.ach.items[size_t(k)].icon);
    if (it == V.ach_icons.end()) continue;
    it->second.used = ++V.use_clock;
    if (it->second.state == AchIconState::Ok) sig += "," + std::to_string(i);
  }
  if (sig != V.ach_sig) {
    V.ach_sig = sig;
    std::string rml;
    for (int i = V.ach_view; i < last; i++) rml += ach_row_rml(V.ach_rows[size_t(i)]);
    set_rml("ach-rows", rml);
    V.ach_shown_sel = -1;
  }
  if (V.ach_shown_sel != V.ach_sel) {
    V.ach_shown_sel = V.ach_sel;
    if (Rml::Element* g = el("ach-rows"))
      for (int i = 0; i < g->GetNumChildren(); i++) set_class(g->GetChild(i), "sel", V.ach_view + i == V.ach_sel);
  }
  const bool up = V.ach_top > 0, down = V.ach_top + V.ach_shown < n;
  set_text("ach-more", std::string(up ? tr("set.more_up") : "") + (up && down ? "  ·  " : "") + (down ? tr("set.more_down") : ""));
}

bool ach_can_retry() {
  return !V.ach_loading && !V.offline && V.ach.appid && (V.ach.state == AchState::Failed || V.ach.state == AchState::Refused);
}

void update_error() {
  set_text("err-msg", V.message.empty() ? tr("error.no_connection") : V.message);
  set_text("err-log", join_log());
}

std::string page_title(int page) {
  if (page == kPageMain) return V.set_appid ? tr("page.game_settings") : tr("page.settings");
  if (page == kPageAdvanced) return tr("page.advanced");
  if (page == kPageCompat) return tr("page.compat");
  if (page == kPageLaunch) return tr("row.launch");
  if (page == kPageModules) return tr("row.modules");
  if (page == kPageExe) return tr("row.main_exe");
  return cat_name(page - kPageCat);
}

std::string profile_name() { return g_recommended ? tr("preset.shared") : g_custom ? tr("preset.custom") : preset_name(g_preset); }

std::string count_changed(int n) {
  return n == 0 ? tr("count.default") : n == 1 ? tr("count.one") : trf("count.many", {std::to_string(n)});
}

std::string mark(const std::string& value, bool at_default) {
  return at_default ? esc(value) : "<span class=\"chg\">" + esc(value) + "</span>";
}
std::string meta_default(const std::string& value, bool at_default) {
  return at_default ? std::string() : esc(trf("meta.default", {value}));
}
std::string warn_then(const std::string& w, const std::string& meta) {
  return "<span class=\"set-warn\">" + esc(w) + "</span>" + (meta.empty() ? "" : "  ·  " + meta);
}

void update_settings() {
  settings_load();
  const std::vector<SetRowRef> rows = settings_rows(V.set_page);
  const int n = int(rows.size());
  const int max_top = std::max(0, n - V.set_shown);
  V.set_sel = std::clamp(V.set_sel, 0, n - 1);
  if (!V.set_sc.coasting()) {
    if (V.set_sel < V.set_top) V.set_top = V.set_sel;
    if (V.set_sel >= V.set_top + V.set_shown) V.set_top = V.set_sel - V.set_shown + 1;
  }
  V.set_top = std::clamp(V.set_top, 0, max_top);
  if (V.set_smooth) {
    const int before = V.set_top;
    V.moving |= V.set_sc.step(V.set_top, max_top, now_s());
    if (V.set_top != before) set_keep_sel(n);
  } else {
    V.set_sc.settle(V.set_top);
  }
  const double view = std::floor(V.set_sc.pos);
  const int off = int(std::lround((V.set_sc.pos - view) * double(row_pitch("set-rows", 50))));
  V.set_view = int(view);
  V.set_built = V.set_shown + (off > 0 ? 1 : 0);
  if (off != V.set_off) {
    V.set_off = off;
    set_shift("set-rows", off);
  }
  const bool tso = std::strcmp(kFexOpts[kOptTSO].values[size_t(g_opt[kOptTSO])].v, "1") == 0;

  set_text("set-title", page_title(V.set_page));
  std::string root = tr("page.settings");
  if (V.set_appid) {
    const AppEntry* a = find_app(V.set_appid);
    root = a ? a->name : "app " + std::to_string(V.set_appid);
  }
  set_text("set-path", V.set_page == kPageMain ? (V.set_appid ? root : "")
                       : V.set_page == kPageExe ? root + "  /  " + tr("row.launch")
                       : !page_is_cat(V.set_page) ? root : root + "  /  " + tr("page.advanced"));
  const bool chip = V.set_page == kPageAdvanced || page_is_cat(V.set_page);
  set_text("set-profile", chip ? trf("set.profile_chip", {profile_name()}) : "");
  set_class("set-profile", "show", chip);
  set_class("set-profile", "custom", hand_changed());

  std::string html;
  for (int i = V.set_view; i < std::min(n, V.set_view + V.set_built); ++i) {
    const SetRowRef& r = rows[size_t(i)];
    const bool confirm = V.set_confirm && V.set_sel == i;
    std::string label, value, cls;
    switch (r.kind) {
      case SetRow::Own:
        label = tr("row.own");
        value = "&lt; " + mark(g_game_own ? tr("row.own.own") : tr("row.own.global"), !g_game_own) + " &gt;";
        break;
      case SetRow::Profile:
        label = tr("row.profile");
        value = "&lt; " + mark(profile_name(), !g_recommended && !g_custom && g_preset == kDefaultPreset) + " &gt;";
        break;
      case SetRow::Modules: {
        const int c = int(g_mods.size());
        label = tr("row.modules");
        value = mark(c ? trf("row.modules.on", {std::to_string(c)}) : std::string(tr("val.none")), c == 0) + " &gt;";
        cls = " link";
        break;
      }
      case SetRow::Module: {
        const Module& m = g_offered[size_t(r.idx)];
        const bool on = module_on(m.id);
        const UpdateStatus u = module_status();
        std::string v = tr(on ? "val.on" : "val.off");
        if (module_busy(m.id)) v = u.step_version == m.id && u.state == UpdateStatus::Working ? update_pct(u) + "%" : std::string(tr("row.modules.queued"));
        else if (!g_mod_have[m.id] && m.size) v += "  ·  " + update_mb(m.size) + " MB";
        label = m.name;
        value = confirm ? esc(tr("row.restore.confirm")) : "&lt; " + mark(v, !on) + " &gt;";
        cls = confirm ? " confirm" : "";
        break;
      }
      case SetRow::Lender:
        label = tr("row.lender");
        value = "&lt; " + mark(tr(g_lender ? "val.on" : "val.off"), g_lender == kDefaultLender) + " &gt;";
        break;
      case SetRow::LenderPos:
        label = tr("row.lender_pos");
        value = "&lt; " + mark(tr(kLenderPos[g_lender_pos].label), g_lender_pos == kDefaultLenderPos) + " &gt;";
        cls = g_lender ? "" : " off";
        break;
      case SetRow::LenderMax:
        label = tr("row.lender_max");
        value = (g_lender_max > kLenderMaxStep ? std::string("&lt; ") : std::string("  ")) +
                mark(lender_max_label(g_lender_max), g_lender_max == kDefaultLenderMax) +
                (g_lender_max < kLenderMaxTop ? " &gt;" : "  ");
        cls = g_lender ? "" : " off";
        break;
      case SetRow::Args: {
        const std::string& a = args_of(V.set_appid);
        label = V.set_appid ? tr("row.args.game") : tr("row.args.all");
        value = mark(a.empty() ? std::string(tr("val.none")) : args_short(a, 30), a.empty()) + " &gt;";
        cls = " link";
        break;
      }
      case SetRow::Launch: {
        const int c = !args_of(V.set_appid).empty() + !exe_of(V.set_appid).empty();
        label = tr("row.launch");
        value = mark(count_changed(c), c == 0) + " &gt;";
        cls = " link";
        break;
      }
      case SetRow::MainExe: {
        const std::string& x = exe_of(V.set_appid);
        label = tr("row.main_exe");
        value = mark(x.empty() ? std::string(tr("exe.steam")) : path_short(x, 36), x.empty()) + " &gt;";
        cls = " link";
        break;
      }
      case SetRow::Exe: {
        const std::string& x = exe_of(V.set_appid);
        label = r.idx < 0 ? std::string(tr("exe.steam")) : path_short(V.exes[size_t(r.idx)], 60);
        if (r.idx < 0 ? x.empty() : same_path(x, V.exes[size_t(r.idx)])) value = mark(tr("exe.in_use"), r.idx < 0);
        else if (r.idx < 0 && V.exe_for == V.set_appid) value = esc(path_short(V.exe_default, 36));
        cls = " act";
        break;
      }
      case SetRow::RamWarn:
        label = tr("row.ram_warn");
        value = "&lt; " +
                mark(ram_warn_gb() ? trf("row.ram_warn.above", {std::to_string(ram_warn_gb())}) : std::string(tr("val.off")),
                     ram_warn_gb() == kRamWarnDefault) +
                " &gt;";
        break;
      case SetRow::Offline:
        label = tr("row.offline");
        value = "&lt; " + mark(tr(g_offline_start ? "val.on" : "val.off"), !g_offline_start) + " &gt;";
        break;
      case SetRow::CloudSync:
        label = tr("row.cloud_sync");
        value = "&lt; " + mark(tr(sg_cloud_sync() ? "val.on" : "val.off"), sg_cloud_sync()) + " &gt;";
        break;
      case SetRow::SessionPlugin: {
        const bool on = session_plugin_state() == SessionPlugin::On;
        label = tr("row.session_plugin");
        value = "&lt; " + mark(tr(on ? "val.on" : "val.off"), !on) + " &gt;";
        break;
      }
      case SetRow::Language:
        label = tr("row.language");
        value = "&lt; " + mark(language_choice_label(i18n_choice()), i18n_choice() < 0) + " &gt;";
        break;
      case SetRow::GameLanguage: {
        const Language* gl = i18n_by_steam(game_lang_forced(V.set_appid));
        label = tr("row.game_language");
        value = "&lt; " + mark(gl ? std::string(gl->native) : trf("lang.auto", {i18n_active().native}), !gl) + " &gt;";
        break;
      }
      case SetRow::Compat:
        label = tr("row.compat");
        value = mark(count_changed(changed_compat()), changed_compat() == 0) + " &gt;";
        cls = " link";
        break;
      case SetRow::Advanced:
        label = tr("row.advanced");
        value = mark(hand_changed() ? tr("row.advanced.custom") : tr("row.advanced.profile"), !hand_changed()) + " &gt;";
        cls = " link";
        break;
      case SetRow::Restore:
        label = tr("row.restore");
        value = esc(confirm ? tr("row.restore.confirm") : settings_at_defaults() ? tr("row.restore.done") : "");
        cls = confirm ? " act confirm" : " act";
        break;
      case SetRow::Update:
        label = tr("row.update");
        value = esc(update_row_value());
        cls = " act";
        break;
      case SetRow::Category:
        label = cat_name(r.idx);
        value = mark(count_changed(changed_options(r.idx)), changed_options(r.idx) == 0) + " &gt;";
        cls = " link";
        break;
      case SetRow::Option: {
        const FexOpt& o = kFexOpts[size_t(r.idx)];
        const int v = g_opt[size_t(r.idx)];
        label = opt_text(o, "label");
        value = "&lt; " + mark(value_label(o.values[size_t(v)]), v == row_default(r.idx)) + " &gt;";
        cls = std::string(V.set_page == kPageMain ? "" : " adv") + (o.needs_tso && !tso ? " off" : "");
        break;
      }
    }
    html += std::string("<div class=\"set-row") + cls + (V.set_sel == i ? " sel" : "") + "\"><span class=\"set-label\">" +
            esc(label) + "</span><span class=\"set-value\">" + value + "</span></div>";
  }
  set_rml("set-rows", html);
  const bool up = V.set_top > 0, down = V.set_top + V.set_shown < n;
  set_text("set-more", std::string(up ? tr("set.more_up") : "") + (up && down ? "  ·  " : "") + (down ? tr("set.more_down") : ""));

  const SetRowRef& s = rows[size_t(V.set_sel)];
  std::string desc, meta;
  switch (s.kind) {
    case SetRow::Profile:
      desc = g_recommended ? std::string(tr("preset.shared.desc")) : g_custom ? std::string(tr("desc.profile.custom")) : preset_desc(g_preset);
      meta = has_recommended() && !g_recommended ? esc(tr("meta.recommended"))
                                                 : meta_default(preset_name(kDefaultPreset), !g_recommended && !g_custom && g_preset == kDefaultPreset);
      break;
    case SetRow::Lender:
      desc = tr("desc.lender");
      meta = meta_default(tr("val.on"), g_lender == kDefaultLender);
      break;
    case SetRow::LenderPos:
      desc = tr("desc.lender_pos");
      meta = meta_default(tr(kLenderPos[kDefaultLenderPos].label), g_lender_pos == kDefaultLenderPos);
      if (!g_lender) meta = warn_then(tr("warn.lender_off"), meta);
      break;
    case SetRow::LenderMax:
      desc = tr("desc.lender_max");
      meta = meta_default(lender_max_label(kDefaultLenderMax), g_lender_max == kDefaultLenderMax);
      if (!g_lender) meta = warn_then(tr("warn.lender_off"), meta);
      break;
    case SetRow::Own: desc = tr("desc.own"); break;
    case SetRow::Modules: desc = tr("desc.modules"); break;
    case SetRow::Module: {
      const Module& m = g_offered[size_t(s.idx)];
      const UpdateStatus u = module_status();
      if (V.set_confirm) meta = esc(tr("meta.module.delete"));
      else if (u.step_version == m.id && u.state == UpdateStatus::Working)
        meta = esc(trf(u.phase == UpdateStatus::Download ? "meta.update.download"
                       : u.phase == UpdateStatus::Verify ? "meta.update.verify" : "meta.update.apply", {update_mb(u.done), update_mb(u.total)}));
      else if (u.step_version == m.id && u.state == UpdateStatus::Failed) meta = warn_then(trf(u.error_key.c_str(), {u.error_detail}), "");
      break;
    }
    case SetRow::Args: {
      const std::string& a = args_of(V.set_appid);
      desc = V.set_appid ? tr("desc.args.game") : tr("desc.args.all");
      if (args_short(a, 30) != a) meta = esc(a);
      if (!g_args.saved) meta = warn_then(trf("err.save_failed", {kArgsFile}), "");
      break;
    }
    case SetRow::Launch: desc = tr("desc.launch"); break;
    case SetRow::MainExe:
      desc = tr("desc.main_exe");
      if (path_short(exe_of(V.set_appid), 36) != exe_of(V.set_appid)) meta = esc(exe_of(V.set_appid));
      if (!g_exe.saved) meta = warn_then(trf("err.save_failed", {kExeFile}), "");
      break;
    case SetRow::Exe: {
      const AppEntry* a = find_app(V.set_appid);
      desc = tr("desc.main_exe");
      if (!a || !a->installed) meta = warn_then(tr("exe.not_installed"), "");
      else if (V.exe_for != V.set_appid) meta = esc(tr("exe.searching"));
      else if (V.exe_failed) meta = warn_then(tr("pc.not_found"), "");
      else if (s.idx < 0) meta = esc(V.exe_default);
      else if (path_short(V.exes[size_t(s.idx)], 60) != V.exes[size_t(s.idx)]) meta = esc(V.exes[size_t(s.idx)]);
      if (!g_exe.saved) meta = warn_then(trf("err.save_failed", {kExeFile}), "");
      break;
    }
    case SetRow::RamWarn:
      desc = tr("desc.ram_warn");
      meta = meta_default(trf("row.ram_warn.above", {std::to_string(kRamWarnDefault)}), ram_warn_gb() == kRamWarnDefault);
      break;
    case SetRow::Offline:
      desc = tr("desc.offline");
      meta = meta_default(tr("val.off"), !g_offline_start);
      break;
    case SetRow::CloudSync:
      desc = tr("desc.cloud_sync");
      meta = meta_default(tr("val.on"), sg_cloud_sync());
      break;
    case SetRow::SessionPlugin:
      desc = tr("desc.session_plugin");
      break;
    case SetRow::Language:
      desc = tr("desc.language");
      if (!g_lang_saved) meta = warn_then(trf("err.save_failed", {SG_SETTINGS_FILE}), "");
      break;
    case SetRow::GameLanguage: {
      // Must match what main.cpp does at launch.
      desc = tr("desc.game_language");
      const std::string forced = game_lang_forced(V.set_appid), wanted = forced.empty() ? i18n_active().steam : forced;
      const std::string got = i18n_resolve_game(wanted, game_lang_supported(V.set_appid));
      const Language* gl = i18n_by_steam(got);
      if (got != wanted) meta = warn_then(trf("warn.game_language", {gl ? gl->native : got}), "");
      if (!g_game_lang_saved) meta = warn_then(trf("err.save_failed", {i18n_game_file(V.set_appid)}), "");
      break;
    }
    case SetRow::Compat: desc = tr("desc.compat"); break;
    case SetRow::Advanced: desc = tr("desc.advanced"); break;
    case SetRow::Restore: desc = tr("desc.restore"); break;
    case SetRow::Update:
      desc = tr("desc.update");
      meta = update_row_meta();
      break;
    case SetRow::Category: desc = cat_desc(s.idx); break;
    case SetRow::Option: {
      const FexOpt& o = kFexOpts[size_t(s.idx)];
      const int d = row_default(s.idx);
      desc = opt_text(o, "desc");
      meta = meta_default(value_label(o.values[size_t(d)]), g_opt[size_t(s.idx)] == d);
      if (o.needs_tso && !tso) meta = warn_then(tr("warn.tso_off"), meta);
      break;
    }
  }
  set_text("set-desc", desc);
  const bool mod = s.kind == SetRow::Module;
  const UpdateStatus us = mod ? module_status() : update_status();
  const bool bar = (mod ? us.step_version == g_offered[size_t(s.idx)].id : s.kind == SetRow::Update) && us.state == UpdateStatus::Working;
  set_class("set-prog", "show", bar);
  if (bar) set_bar("set-prog-fill", us.total ? std::min(100.0, double(us.done) * 100.0 / double(us.total)) : 0.0);
  set_rml("set-meta", meta);
}

bool module_deletable(const std::vector<SetRowRef>& rows) {
  const SetRowRef& r = rows[size_t(std::clamp(V.set_sel, 0, int(rows.size()) - 1))];
  if (r.kind != SetRow::Module) return false;
  const std::string& id = g_offered[size_t(r.idx)].id;
  return g_mod_have[id] && !module_busy(id);
}

// Older themes on the SD don't have the page.
bool ach_offered() { return el("scr-ach") != nullptr; }

void update_hints(Screen s) {
  std::string h;
  if (upd_open()) {
    if (V.upd == Upd::Ask) h = hint(Key::A, tr("hint.update.apply")) + hint(Key::B, tr("upd.later"));
    if (V.upd == Upd::Failed) h = hint(Key::A, tr("hint.retry")) + hint(Key::B, tr("upd.later"));
    if (V.upd == Upd::Plugin) h = hint(Key::A, tr("hint.install")) + hint(Key::B, tr("plugin.no"));
    if (V.upd == Upd::Module) h = hint(Key::A, tr("module.ask.yes")) + hint(Key::B, tr("module.ask.no"));
    if (V.upd == Upd::Saving) h = hint(Key::A, tr("hint.hide")) + hint(Key::B, tr("hint.cancel"));
    set_rml("hints", h + hint(Key::Plus, tr("hint.exit")));
    return;
  }
  if (save_open()) {
    set_rml("hints", hint(Key::UpDown, tr("hint.choose"), true) + hint(Key::A, tr("hint.confirm")) + hint(Key::B, tr("save.later")) +
                         hint(Key::Plus, tr("hint.exit")));
    return;
  }
  if (V.acct_open) {
    h = hint(Key::UpDown, tr("hint.choose"), true) + hint(Key::A, tr("hint.open")) +
        hint(Key::B, tr(V.acct_page == 1 && !V.account.empty() ? "hint.back" : "hint.filter_close")) + hint(Key::Plus, tr("hint.exit"));
    if (V.acct_confirm) h = hint(Key::A, tr("acct.logout")) + hint(Key::B, tr("hint.cancel")) + hint(Key::Plus, tr("hint.exit"));
    set_rml("hints", h);
    return;
  }
  switch (s) {
    case Screen::Login:
      h = hint(Key::B, tr("hint.new_qr")) + (V.saved_accounts.empty() || V.switching ? "" : hint(Key::ZL, tr("acct.accounts"), true)) +
          hint(Key::Plus, tr("hint.exit"));
      break;
    case Screen::Library:
      if (V.filter_open) {
        h = hint(Key::A, tr("hint.filter_toggle")) + (V.filters.empty() ? "" : hint(Key::X, tr("hint.filter_clear"))) +
            hint(Key::B, tr("hint.filter_close")) + hint(Key::Plus, tr("hint.exit"));
        break;
      }
      h = hint(Key::A, tr("hint.details")) + hint(Key::ZL, tr("hint.account"), true) + hint(Key::ZR, tr("hint.view"), true) +
          hint(Key::Y, tr("hint.search")) + hint(Key::Minus, tr("hint.settings"));
      if (!V.apps.empty()) {
        int st = dl_state(V.apps[size_t(V.sel)].appid);
        if (st == kDlQueued) h += hint(Key::X, tr("hint.dequeue"));
        if (st == kDlInterrupted) h += hint(Key::X, tr("hint.resume"));
      }
      h += (!V.search.empty() ? hint(Key::B, tr("hint.clear_search")) : g_toasts.empty() ? "" : hint(Key::B, tr("hint.clear_toast"))) +
           hint(Key::Plus, tr("hint.exit"));
      break;
    case Screen::Detail: {
      const AppEntry* a = find_app(V.detail_appid);
      bool inst = a && a->installed;
      int st = dl_state(V.detail_appid);
      const char* back = tr("hint.back");
      const std::string ach = ach_offered() ? hint(Key::ZR, tr("hint.achievements"), true) : "";
      if (st == kDlRunning) h = (V.cancelling ? "" : hint(Key::X, tr("hint.cancel_download"))) + ach + hint(Key::B, back);
      else if (V.deleting) h = hint(Key::B, back);
      else if (V.confirm_delete == V.detail_appid) h = hint(Key::A, tr("hint.delete")) + hint(Key::B, tr("hint.keep"));
      else if (st == kDlQueued) h = hint(Key::A, tr("hint.dequeue")) + ach + hint(Key::B, back);
      else if (inst && a->remote)
        h = hint(Key::A, tr("hint.pc_play")) + (on_pc(V.detail_appid) ? hint(Key::L, tr("hint.pc_copy"), true) : "") + hint(Key::X, tr("hint.install")) +
            hint(Key::Y, tr("hint.delete")) + ach + hint(Key::B, back);
      else if (inst)
        h = hint(Key::A, tr("hint.play")) + hint(Key::X, st == kDlInterrupted ? tr("hint.resume_update") : tr("hint.verify")) +
            hint(Key::Y, tr("hint.delete")) + ach + hint(Key::Minus, tr("hint.settings")) + hint(Key::B, back);
      else if (st == kDlInterrupted)
        h = hint(Key::A, tr("hint.resume")) + (on_pc(V.detail_appid) ? hint(Key::L, tr("hint.pc_copy"), true) : "") + hint(Key::Y, tr("hint.delete")) + ach + hint(Key::B, back);
      else if (on_pc(V.detail_appid))
        h = hint(Key::A, tr("hint.install")) + hint(Key::L, tr("hint.pc_copy"), true) + hint(Key::R, tr("hint.pc_play"), true) + ach + hint(Key::B, back);
      else h = hint(Key::A, tr("hint.install")) + ach + hint(Key::Minus, tr("hint.settings")) + hint(Key::B, back);
      h += hint(Key::Plus, tr("hint.exit"));
      break;
    }
    case Screen::Settings: {
      settings_load();
      const std::vector<SetRowRef> rows = settings_rows(V.set_page);
      const SetRow k = rows[size_t(std::clamp(V.set_sel, 0, int(rows.size()) - 1))].kind;
      if (V.set_confirm) {
        h = hint(Key::A, tr(k == SetRow::Module ? "hint.delete" : "hint.restore")) + hint(Key::B, tr("hint.cancel"));
      } else {
        h = hint(Key::UpDown, tr("hint.choose"), true);
        if (k == SetRow::Compat || k == SetRow::Advanced || k == SetRow::Category || k == SetRow::Launch || k == SetRow::MainExe || k == SetRow::Modules) h += hint(Key::A, tr("hint.open"));
        else if (k == SetRow::Args) h += hint(Key::A, tr("hint.edit"));
        else if (k == SetRow::Exe) h += hint(Key::A, tr("hint.confirm"));
        else if (k == SetRow::Restore) h += hint(Key::A, tr("hint.restore"));
        else if (k == SetRow::Update) {
          if (const char* a = update_row_action()) h += hint(Key::A, tr(a));
        } else h += hint(Key::LeftRight, tr("hint.change"), true);
        if (V.set_page == kPageCompat || page_is_cat(V.set_page)) h += hint(Key::X, tr("row.restore"));
        if (module_deletable(rows)) h += hint(Key::X, tr("hint.delete"));
        h += hint(Key::B, tr("hint.back"));
      }
      h += hint(Key::Plus, tr("hint.exit"));
      break;
    }
    case Screen::Ach:
      h = (ach_can_retry() ? hint(Key::A, tr("hint.retry")) : V.ach_rows.empty() ? "" : hint(Key::UpDown, tr("hint.choose"), true)) +
          hint(Key::B, tr("hint.back")) + hint(Key::Plus, tr("hint.exit"));
      break;
    case Screen::Error:
      h = hint(Key::A, tr("hint.retry")) + (V.offline ? "" : hint(Key::X, tr("hint.pc_ip"))) + (V.offline ? "" : hint(Key::Y, tr("hint.go_offline"))) +
          (V.switching ? "" : hint(Key::ZL, tr("hint.account"), true)) + hint(Key::Plus, tr("hint.exit"));
      break;
    case Screen::Busy: h = (V.phase == Phase::FindingPc ? hint(Key::A, tr("hint.skip_pc")) + hint(Key::X, tr("hint.pc_ip")) : "") + (V.offline ? "" : hint(Key::Y, tr("hint.go_offline"))) + hint(Key::Plus, tr("hint.exit")); break;
    default: h = hint(Key::Plus, tr("hint.exit")); break;
  }
  set_rml("hints", h);
}

const char* screen_id(Screen s) {
  switch (s) {
    case Screen::Busy: return "scr-busy";
    case Screen::Login: return "scr-login";
    case Screen::Library: return "scr-library";
    case Screen::Detail: return "scr-detail";
    case Screen::Settings: return "scr-settings";
    case Screen::Error: return "scr-error";
    case Screen::Ach: return "scr-ach";
    default: return "";
  }
}

int screen_key(Screen s) { return int(s) * 1000 + (s == Screen::Settings ? V.set_page : 0); }

int screen_depth(int key) {
  const Screen s = Screen(key / 1000);
  const int page = key % 1000;
  switch (s) {
    case Screen::Library: return 0;
    case Screen::Detail: return 1;
    case Screen::Ach: return 2;
    case Screen::Settings: return 2 + (page == kPageMain ? 0 : page < kPageCat ? 1 : 2);
    default: return -1;
  }
}

void start_transition(int from, int to) {
  const int a = screen_depth(from), b = screen_depth(to);
  g_tr.pending = true;
  g_tr.active = false;
  g_tr.dir = a < 0 || b < 0 || a == b ? 0 : b > a ? 1 : -1;
  g_tr.dur = from / 1000 == to / 1000 ? kPageTransitionS : kTransitionS;
  g_tr.from = from;
  g_tr.to = to;
  g_tr.frames = 0;
  g_tr.asked = now_s();
  g_tr.worst_gap = g_tr.worst_update = 0;
}

// The UI must never wait for an animation.
void interrupt_motion() {
  if (g_tr.active || g_tr.pending) V.dirty = true;
  g_tr.active = g_tr.pending = false;
}

}  // namespace

bool ui_init(int width, int height, UiRenderer* renderer, void (*log)(const char* line)) {
  if (g_ready) return true;
  if (!renderer) return false;
  g_log = log;
  g_system.log = log;
  g_renderer = renderer;
  g_renderer->provider = &g_provider;
  // Nothing carries over from the old document.
  V.texts.clear();
  V.grid_sig.clear();
  V.shown_sel = -1;
  V.screen = Screen::None;
  V.screen_key = -1;
  V.qr_text.clear();
  V.clock.clear();
  V.lib_off = V.set_off = V.ach_off = 0;
  V.lib_sc.snap = V.set_sc.snap = V.ach_sc.snap = true;
  V.ach_sig.clear();
  V.frames = 0;
  V.dirty = true;
  g_lang_gen = -1;
  if (g_groups.empty()) build_groups();
  g_tr = TransitionState();
  Rml::SetSystemInterface(&g_system);
  Rml::SetRenderInterface(&g_renderer->rml());
  if (!Rml::Initialise()) {
    logf("ui: Rml::Initialise failed");
    return false;
  }
  g_ready = true;
  if (!load_fonts()) {
    logf("ui: no font (neither the theme's font.ttf nor the system's)");
    ui_shutdown();
    return false;
  }
  g_ctx = Rml::CreateContext("main", Rml::Vector2i(width, height));
  if (!g_ctx) {
    logf("ui: CreateContext failed");
    ui_shutdown();
    return false;
  }
  std::string theme = "built into the code";
  for (const std::string& dir : theme_dirs()) {
    std::string f = dir + "shell.rml";
    if (!file_exists(f)) continue;
    g_doc = g_ctx->LoadDocument(f);
    if (g_doc) {
      theme = f;
      break;
    }
    logf("ui: theme %s is invalid", f.c_str());
  }
  if (!g_doc) g_doc = g_ctx->LoadDocumentFromMemory(kFallbackRml, "builtin");
  if (!g_doc) {
    logf("ui: no theme document");
    ui_shutdown();
    return false;
  }
  g_doc->Show();
  V.cols = attr_int("grid", "data-cols", 6, 1, 12);
  V.rows = attr_int("grid", "data-rows", 2, 1, 8);
  V.set_shown = attr_int("set-rows", "data-rows", 6, 2, 20);
  V.ach_shown = attr_int("ach-rows", "data-rows", 6, 2, 20);
  V.filter_shown = attr_int("filter-rows", "data-rows", 9, 3, 30);
  V.lib_smooth = el("grid-clip") != nullptr;
  V.set_smooth = el("set-clip") != nullptr;
  V.ach_smooth = el("ach-clip") != nullptr;
  logf("ui: ready (%dx%d, %s, theme %s, grid %dx%d, smooth scrolling %s/%s)", width, height, g_renderer->name(),
       theme.c_str(), V.cols, V.rows, V.lib_smooth ? "yes" : "no", V.set_smooth ? "yes" : "no");
  return true;
}

void ui_input(Shared& sh, uint32_t down, uint32_t rep) {
  if (!g_ready || V.starting) return;
  if (down | rep) {
    interrupt_motion();
    V.lib_sc.vel = V.set_sc.vel = V.ach_sc.vel = 0;
  }
  Screen s = pick_screen();
  std::lock_guard<std::mutex> l(sh.mu);
  if (upd_open()) {
    upd_input(sh, down);
    return;
  }
  if (V.acct_open) {
    if (V.switching) V.acct_open = false;
    else acct_input(sh, down, rep);
    return;
  }
  if (save_open()) {
    save_input(sh, down, rep);
    return;
  }
  if ((down & kBtnZL) && acct_allowed() && s != Screen::Busy) {
    acct_open_menu();
    return;
  }
  switch (s) {
    case Screen::Login:
      if (down & kBtnB) sh.req_new_qr = true;
      break;
    case Screen::Library: {
      if (V.filter_open) {
        if (down & (kBtnB | kBtnZR)) {
          V.filter_open = false;
          V.dirty = true;
          break;
        }
        if (rep & kBtnUp) filter_move(-1);
        if (rep & kBtnDown) filter_move(+1);
        if (down & kBtnA) filter_activate(V.filter_sel);
        if ((down & kBtnX) && !V.filters.empty()) {
          V.filters.clear();
          filters_changed();
        }
        break;
      }
      if (down & kBtnZR) {
        build_filter_rows();
        V.filter_open = true;
        V.filter_sel = 1 + V.group;   // under the first header
        V.filter_top = 0;
        V.dirty = true;
        break;
      }
      if (down & (kBtnL | kBtnR)) {
        const int n = int(g_groups.size());
        set_group((V.group + ((down & kBtnR) ? 1 : n - 1)) % n);
      }
      if (down & kBtnY) V.search_req = true;
      if (down & kBtnMinus) {
        V.settings = true;
        V.set_appid = 0;
        V.set_page = kPageMain;
        V.set_confirm = false;
        V.set_sel = V.set_top = 0;
        V.dirty = true;
        break;
      }
      if ((down & kBtnB) && !V.search.empty() && V.apps.empty()) {
        V.search.clear();
        apply_group();
        break;
      }
      int n = int(V.apps.size()), old = V.sel;
      if (!n) break;
      if (rep & kBtnLeft) V.sel = std::max(0, V.sel - 1);
      if (rep & kBtnRight) V.sel = std::min(n - 1, V.sel + 1);
      if ((rep & kBtnUp) && V.sel >= V.cols) V.sel -= V.cols;
      if ((rep & kBtnDown) && V.sel / V.cols < (n - 1) / V.cols) V.sel = std::min(n - 1, V.sel + V.cols);
      if (V.sel != old) V.dirty = true;
      if (down & kBtnX) {
        uint32_t id = V.apps[size_t(V.sel)].appid;
        int st = dl_state(id);
        if (st == kDlQueued) dequeue(sh, id);
        else if (st == kDlInterrupted) enqueue(sh, id);
      }
      if (down & kBtnA) {
        V.detail = true;
        V.confirm_delete = 0;
        V.detail_appid = V.apps[size_t(V.sel)].appid;
        sh.message.clear();
        sh.gen++;
      }
      if ((down & kBtnB) && !V.search.empty()) {
        V.search.clear();
        apply_group();
      } else if ((down & kBtnB) && !g_toasts.empty()) {
        toasts_clear();
      }
      break;
    }
    case Screen::Detail: {
      const uint32_t id = V.detail_appid;
      const AppEntry* a = find_app(id);
      const bool inst = a && a->installed;
      const int st = dl_state(id);
      const bool online = V.phase == Phase::Library || V.phase == Phase::Installing;
      if (down & kBtnB) {
        if (V.confirm_delete) {
          V.confirm_delete = 0;
          V.dirty = true;
        } else {
          V.detail = false;
          sh.message.clear();
          sh.gen++;
        }
        break;
      }
      if ((down & kBtnZR) && ach_offered() && !V.confirm_delete && !V.deleting && !sh.req_uninstall) {
        ach_close(sh);
        V.ach_open = true;
        V.ach_sel = V.ach_top = 0;
        ach_ask(sh, id);
        break;
      }
      if (st == kDlRunning) {
        if ((down & kBtnX) && !sh.cancel) {
          sh.cancel = true;
          sh.gen++;
        }
        break;
      }
      if (V.deleting || sh.req_uninstall) break;
      if (V.confirm_delete == id) {
        if (down & kBtnA) {
          sh.req_uninstall = id;
          sh.message.clear();
          sh.gen++;
          V.confirm_delete = 0;
        }
        break;
      }
      if (st == kDlQueued) {
        if (down & kBtnA) dequeue(sh, id);
        break;
      }
      if ((down & kBtnY) && (inst || st == kDlInterrupted)) {
        V.confirm_delete = id;
        V.dirty = true;
        break;
      }
      if (down & kBtnMinus) {
        V.settings = true;
        V.set_appid = id;
        g_shared = profile_for(id);
        g_set_loaded = false;   // to compare with them
        g_offered = modules_offered();
        settings_load();
        for (const std::string& id : g_mods)
          if (std::none_of(g_offered.begin(), g_offered.end(), [&](const Module& m) { return m.id == id; })) {
            Module gone;   // so it can be turned off
            gone.id = gone.name = id;
            g_offered.push_back(gone);
          }
        modules_look();
        V.set_page = kPageMain;
        V.set_confirm = false;
        V.set_sel = V.set_top = 0;
        V.dirty = true;
        break;
      }
      const bool pc_offer = on_pc(id) && online && (!inst || a->remote);
      if ((down & kBtnL) && pc_offer) {
        if (std::find(sh.pc_copy.begin(), sh.pc_copy.end(), id) == sh.pc_copy.end()) sh.pc_copy.push_back(id);
        enqueue(sh, id);
        break;
      }
      if ((down & kBtnR) && pc_offer && !inst && st == kDlNone) {
        V.launch_req = id;
        V.launch_pc = true;
        sh.message.clear();
        sh.gen++;
        break;
      }
      if ((down & kBtnA) && inst && online) {
        V.launch_req = id;
        sh.message.clear();
        sh.gen++;
      } else if ((down & (inst ? kBtnX : kBtnA)) && online) {
        enqueue(sh, id);
      }
      break;
    }
    case Screen::Ach: {
      if (down & kBtnB) {
        ach_close(sh);
        break;
      }
      if ((down & kBtnA) && ach_can_retry()) {
        V.ach = AchList();
        V.ach_rows.clear();
        ach_ask(sh, V.detail_appid);
        break;
      }
      const int step = (rep & kBtnDown) ? 1 : (rep & kBtnUp) ? -1 : 0;
      int i = V.ach_sel + step;
      if (step && !ach_selectable(i)) i += step;
      if (step && ach_selectable(i)) {
        V.ach_sel = i;
        V.dirty = true;
      }
      break;
    }
    case Screen::Settings: {
      settings_load();
      V.dirty = true;
      // sh.mu is held and the log takes it too. ui_update writes it.
      auto logged = [] {
        V.pending_log = std::string("ui: settings: ") + (g_recommended ? "recommended" : g_custom ? "custom" : kPresets[g_preset].key) +
                        ", lender " + (g_lender ? "on" : "off") + " " + kLenderPos[g_lender_pos].key +
                        (g_set_saved ? "" : " (not saved)");
      };
      if (down & kBtnMinus) {
        V.settings = V.set_confirm = false;
        break;
      }
      if (V.set_confirm) {
        if (!(down & ~uint32_t(kBtnPlus))) break;
        V.set_confirm = false;
        if (down & kBtnA) {
          const SetRowRef r = settings_rows(V.set_page)[size_t(V.set_sel)];
          if (r.kind == SetRow::Module) module_delete(g_offered[size_t(r.idx)]);
          else settings_restore_all();
          logged();
        }
        break;
      }
      if (down & kBtnB) {
        if (V.set_page == kPageMain) V.settings = false;
        V.set_sel = V.set_page == kPageAdvanced ? main_row(SetRow::Advanced)
                    : V.set_page == kPageCompat ? main_row(SetRow::Compat)
                    : V.set_page == kPageLaunch ? main_row(SetRow::Launch)
                    : V.set_page == kPageModules ? main_row(SetRow::Modules)
                    : V.set_page == kPageExe ? 1 : V.set_page - kPageCat;
        V.set_page = V.set_page == kPageExe ? kPageLaunch : page_is_cat(V.set_page) ? kPageAdvanced : kPageMain;
        V.set_top = 0;
        break;
      }
      const std::vector<SetRowRef> rows = settings_rows(V.set_page);
      const int n = int(rows.size());
      if (rep & kBtnUp) V.set_sel = (V.set_sel + n - 1) % n;
      if (rep & kBtnDown) V.set_sel = (V.set_sel + 1) % n;
      if (rep & (kBtnUp | kBtnDown)) break;
      const SetRowRef r = rows[size_t(V.set_sel)];
      if ((down & kBtnX) && V.set_page == kPageCompat) {
        settings_restore_compat();
        logged();
        break;
      }
      if ((down & kBtnX) && page_is_cat(V.set_page)) {
        settings_restore_category(V.set_page - kPageCat);
        logged();
        break;
      }
      if ((down & kBtnX) && module_deletable(rows)) {
        V.set_confirm = true;
        break;
      }
      if (down & kBtnA) {
        if (r.kind == SetRow::Modules) {
          V.set_page = kPageModules;
          V.set_sel = V.set_top = 0;
          break;
        }
        if (r.kind == SetRow::Compat || r.kind == SetRow::Advanced || r.kind == SetRow::Category) {
          V.set_page = r.kind == SetRow::Compat     ? kPageCompat
                       : r.kind == SetRow::Advanced ? kPageAdvanced
                                                    : kPageCat + r.idx;
          V.set_sel = V.set_top = 0;
          break;
        }
        if (r.kind == SetRow::Launch || r.kind == SetRow::MainExe) {
          V.set_page = r.kind == SetRow::Launch ? kPageLaunch : kPageExe;
          V.set_sel = V.set_top = 0;
          if (r.kind == SetRow::MainExe) {
            const std::vector<SetRowRef> list = settings_rows(kPageExe);
            for (size_t i = 1; i < list.size(); ++i)
              if (same_path(V.exes[size_t(list[i].idx)], exe_of(V.set_appid))) V.set_sel = int(i);
            const AppEntry* a = find_app(V.set_appid);
            if (a && a->installed) sh.exe_want = V.set_appid;   // the game may have been updated
          }
          break;
        }
        if (r.kind == SetRow::Exe) {
          const std::string x = r.idx < 0 ? std::string() : V.exes[size_t(r.idx)];
          g_exe.set(V.set_appid, x);
          if (!g_scanned.get(V.set_appid).empty()) g_scanned.set(V.set_appid, "");
          V.pending_log = "ui: executable of " + std::to_string(V.set_appid) + ": " + (x.empty() ? "Steam's" : x) + (g_exe.saved ? "" : " (not saved)");
          break;
        }
        if (r.kind == SetRow::Restore) {
          V.set_confirm = true;
          break;
        }
        if (r.kind == SetRow::Args) {
          V.args_req = true;
          V.args_appid = V.set_appid;
          break;
        }
        if (r.kind == SetRow::Update) {
          const UpdateStatus u = update_status();
          if (update_running()) break;
          if (u.restart_needed && (u.state == UpdateStatus::Done || u.state == UpdateStatus::Idle)) V.restart_req = true;
          else if (u.state == UpdateStatus::Available || u.state == UpdateStatus::Failed) update_apply();
          else update_check();
          break;
        }
      }
      if (r.kind == SetRow::Update || r.kind == SetRow::Modules || r.kind == SetRow::Launch || r.kind == SetRow::Args || r.kind == SetRow::MainExe || r.kind == SetRow::Exe) break;
      int step = (rep & kBtnRight) || (down & kBtnA) ? 1 : (rep & kBtnLeft) ? -1 : 0;
      if (step && settings_change(r, step)) logged();
      break;
    }
    case Screen::Error:
    case Screen::Busy:
      if ((down & kBtnA) && s == Screen::Error) sh.req_retry = true;
      if ((down & kBtnA) && sh.phase == Phase::FindingPc) sh.skip_pc = true;
      if ((down & kBtnX) && !V.offline && (sh.phase == Phase::FindingPc || s == Screen::Error)) {
        sh.pc_typing = true;
        V.pc_ip_req = true;
      }
      if ((down & kBtnY) && !V.offline) {
        sh.req_offline = sh.req_retry = true;
        sh.message = tr("offline.entering");
        sh.message_error = false;
        sh.gen++;
      }
      break;
    default:
      break;
  }
}

bool ui_update(Shared& sh) {
  if (!g_ready) return false;
  const double update_t0 = now_s();
  if (!V.pending_log.empty()) {   // sh.mu is free here
    std::string line;
    line.swap(V.pending_log);
    logf("%s", line.c_str());
  }
  i18n_flush_log();
  if (i18n_generation() != g_lang_gen) {
    const bool changed = g_lang_gen >= 0;
    g_lang_gen = i18n_generation();
    apply_static_texts(g_doc);
    if (changed) {
      build_groups();
      apply_group();
      g_game_sup_cache.clear();
    }
    V.grid_sig.clear();
    V.dirty = true;
  }
  sync(sh);
  Screen s = pick_screen();
  if (s == Screen::Settings) {
    const int ug = update_status().gen;
    if (ug != V.update_gen) {
      V.update_gen = ug;
      V.dirty = true;
    }
    const UpdateStatus m = module_status();
    if (m.gen != V.module_gen) {
      V.module_gen = m.gen;
      if (m.state != UpdateStatus::Working) modules_look();
      V.dirty = true;
    }
  }
  if (s != V.screen) {
    if (V.screen != Screen::None) set_class(screen_id(V.screen), "show", false);
    set_class(screen_id(s), "show", true);
    V.screen = s;
  }
  const int key = screen_key(s);
  if (key != V.screen_key) {
    if (V.screen_key >= 0 && V.frames > 0) start_transition(V.screen_key, key);
    V.screen_key = key;
    V.lib_sc.stop();   // the transition is already the motion
    V.set_sc.stop();
    V.ach_sc.stop();
    V.lib_sc.snap = V.set_sc.snap = V.ach_sc.snap = true;
    V.dirty = true;
  }
  V.moving = false;
  update_status_bar(sh);
  if (s != Screen::Detail) set_rml("bg", "");
  switch (s) {
    case Screen::Busy: update_busy(); break;
    case Screen::Login: update_login(); break;
    case Screen::Library: update_library(); break;
    case Screen::Detail: update_detail(sh); break;
    case Screen::Settings: update_settings(); break;
    case Screen::Ach: update_ach(); break;
    case Screen::Error: update_error(); break;
    default: break;
  }
  update_account_menu();
  update_save_question();
  update_start_update(sh);
  update_plugin_start();
  update_hints(s);
  update_toasts();
  update_starting();
  evict_covers();
  evict_ach_icons();
  bool draw = V.dirty || V.moving || g_tr.pending || g_tr.active || (g_ctx && g_ctx->GetNextUpdateDelay() <= 0.0);
  V.dirty = false;
  g_update_s = now_s() - update_t0;
  return draw;
}

void ui_render() {
  if (!g_ready || !g_ctx || !g_renderer) return;
  g_ctx->Update();
  const bool keep = g_tr.pending;
  if (!g_renderer->begin_frame(keep)) return;
  g_ctx->Render();
  const double now = now_s();
  if (keep) {
    g_tr.pending = false;
    g_tr.active = true;
    g_tr.start = now - 1.0 / 60.0;
    g_tr.last = g_tr.asked;
  }
  Transition tr;
  if (g_tr.active) {
    const double t = (now - g_tr.start) / g_tr.dur;
    g_tr.worst_gap = std::max(g_tr.worst_gap, now - g_tr.last);
    g_tr.worst_update = std::max(g_tr.worst_update, g_update_s);
    g_tr.last = now;
    if (t >= 1.0) {
      g_tr.active = false;
      logf("ui: transition %d -> %d: %d frames in %.0f ms (request to 1st frame %.0f ms), worst interval %.0f ms, "
           "worst ui_update %.0f ms", g_tr.from, g_tr.to, g_tr.frames, (now - g_tr.start) * 1000.0,
           (g_tr.start + 1.0 / 60.0 - g_tr.asked) * 1000.0, g_tr.worst_gap * 1000.0, g_tr.worst_update * 1000.0);
    } else {
      g_tr.frames++;
    }
  }
  if (g_tr.active) {
    const double t = (now - g_tr.start) / g_tr.dur;
    if (t >= 1.0) {
      g_tr.active = false;
    } else {
      const double e = 1.0 - std::pow(1.0 - std::max(0.0, t), 3.0);
      tr.mix = float(e);
      tr.shift = int(std::lround(double(g_tr.dir) * (1.0 - e) * kSlidePx));
      tr.band_y0 = 0;
      tr.band_y1 = int(g_ctx->GetDimensions().y);
      if (Rml::Element* scr = el(screen_id(V.screen))) {
        tr.band_y0 = int(scr->GetAbsoluteOffset(Rml::BoxArea::Border).y);
        tr.band_y1 = tr.band_y0 + int(scr->GetBox().GetSize(Rml::BoxArea::Border).y);
      }
    }
  }
  g_renderer->end_frame(tr);
  V.frames++;
}

void ui_settle() {
  g_tr.active = g_tr.pending = false;
  V.lib_sc.settle(V.top_row);
  V.set_sc.settle(V.set_top);
  V.ach_sc.settle(V.ach_top);
  V.dirty = true;
}

bool ui_take_search(std::string& current) {
  if (!V.search_req) return false;
  V.search_req = false;
  current = V.search;
  return true;
}

void ui_set_search(const std::string& text) {
  std::string t = text;
  while (!t.empty() && t.back() == ' ') t.pop_back();
  while (!t.empty() && t.front() == ' ') t.erase(t.begin());
  if (t == V.search) return;
  V.search = t;
  apply_group();
}

bool ui_take_pc_ip() {
  const bool r = V.pc_ip_req;
  V.pc_ip_req = false;
  return r;
}

bool ui_take_args(uint32_t& appid, std::string& current) {
  if (!V.args_req) return false;
  V.args_req = false;
  appid = V.args_appid;
  current = args_of(appid);
  return true;
}

void ui_set_args(uint32_t appid, const std::string& text) {
  g_args.set(appid, text);
  V.dirty = true;
  logf("ui: arguments of %s: \"%s\"%s", appid ? std::to_string(appid).c_str() : "every game", args_of(appid).c_str(),
       g_args.saved ? "" : " (not saved)");
}

std::string ui_game_settings(uint32_t appid) {
  g_own_cache.erase(appid);   // the file may have changed on the SD
  return game_has_own(appid) ? game_settings_path(appid) : std::string();
}

namespace {
std::vector<Module> g_launch_offered;
std::vector<std::string> g_launch_mods;   // of the game that starts

void launch_mods(uint32_t appid) {
  g_launch_offered = modules_offered();
  g_launch_mods.clear();
  FILE* f = std::fopen(ui_game_settings(appid).c_str(), "r");
  if (!f) return;
  char line[1024];
  while (std::fgets(line, sizeof line, f))
    if (std::strncmp(line, "modules=", 8) == 0) g_launch_mods = module_ids(std::string(line + 8, std::strcspn(line + 8, " \r\n")));
  std::fclose(f);
  g_launch_mods = modules_resolve(g_launch_mods, g_launch_offered);
}
}

int ui_recommend_modules(Shared& sh, uint32_t appid, bool start) {
  if (start) {
    g_rec = Recommend();
    if (V.upd != Upd::Off || !el("upd-title")) return 0;
    launch_mods(appid);
    const std::vector<std::string> seen = module_ids(g_scanned.get(appid));
    const std::vector<Module> offered = modules_offered();
    for (const Module& m : offered) {
      auto in = [&](const std::vector<std::string>& v) { return std::find(v.begin(), v.end(), m.id) != v.end(); };
      std::vector<std::string> with = g_launch_mods;
      with.push_back(m.id);
      if (m.signatures.empty() || in(seen) || in(g_launch_mods) || !in(modules_resolve(with, offered))) continue;
      if (V.offline && !module_installed(m.id)) continue;
      g_rec.mods.push_back(m);
    }
    if (g_rec.mods.empty()) return 0;
    g_rec.appid = appid;
    g_rec.t = now_s();
    const AppEntry* a = find_app(appid);
    set_text("start-title", tr("launch.module.scan"));
    set_text("start-name", trf("launch.module.skip", {a ? a->name : ""}));
    V.dirty = true;
    std::lock_guard<std::mutex> l(sh.mu);
    sh.scan_exe = ui_launch_exe(appid);
    sh.scan_mods = g_rec.mods;
    sh.scan_stop = false;
    sh.scan_want = appid;
    return 1;
  }
  if (!g_rec.appid) return 0;
  bool ok = false;
  {
    std::lock_guard<std::mutex> l(sh.mu);
    if (g_rec.skip || now_s() - g_rec.t > 30) {
      sh.scan_stop = true;
      sh.scan_want = 0;
    } else if (sh.scan_want) {
      return 1;
    } else {
      ok = !sh.scan_failed;
      g_rec.found = modules_resolve(sh.scan_found, g_rec.mods);
    }
  }
  if (ok && !g_rec.found.empty()) {
    upd_set(Upd::Module);
    interrupt_motion();
    return -1;
  }
  if (ok) recommend_done();
  ui_set_starting(appid);
  ui_set_starting_title(tr("launch.starting"));
  return 0;
}

int ui_prepare_modules(uint32_t appid, bool start, std::string& error) {
  if (start) launch_mods(appid);
  bool waited = !start;
  for (const std::string& id : g_launch_mods) {
    const Module* m = nullptr;
    for (const Module& o : g_launch_offered)
      if (o.id == id) m = &o;
    const std::string name = m ? m->name : id;
    if (start) {
      const int have = module_installed(id);
      if (have && (!m || have >= m->version)) continue;
      const bool asked = m && !V.offline && module_install(*m);
      if (asked || have) continue;   // an old one still works
      error = m && !V.offline ? std::string(tr("launch.updating")) : trf(m ? "launch.module.offline" : "launch.module.unknown", {name});
      ui_cancel_modules();
      return -1;
    }
    if (module_busy(id)) {
      const UpdateStatus u = module_status();
      set_text("start-title", u.step_version == id ? trf("launch.module.wait", {update_pct(u)}) : std::string(tr("row.modules.queued")));
      set_text("start-name", trf("launch.module.name", {name}));
      V.dirty = true;
      return 1;
    }
    if (module_installed(id)) continue;
    const UpdateStatus u = module_status();
    if (u.step_version == id && u.state == UpdateStatus::Failed)
      error = trf("launch.module.failed", {name, trf(u.error_key.c_str(), {u.error_detail})});
    ui_cancel_modules();
    return -1;
  }
  if (!waited) return g_launch_mods.empty() ? 0 : 1;   // looks again now that all were asked for
  if (!g_launch_mods.empty()) {
    ui_set_starting(appid);
    ui_set_starting_title(tr("launch.starting"));
  }
  return 0;
}

void ui_cancel_modules() {
  g_rec.skip = true;
  for (const std::string& id : g_launch_mods) module_cancel(id);
}

std::string ui_modules_env(uint32_t appid) {
  launch_mods(appid);
  return modules_env(g_launch_mods);
}

std::string ui_launch_exe(uint32_t appid) {
  const std::string& x = exe_of(appid);   // may have been edited by hand, keep it inside the game's folder
  const bool bad = x.empty() || x[0] == '/' || ("/" + x + "/").find("/../") != std::string::npos || x.find_first_of("\\:\"") != std::string::npos;
  return bad ? std::string() : x;
}

std::string ui_launch_args(uint32_t appid) {
  std::string a = args_of(0), g = args_of(appid);
  if (!a.empty() && !g.empty()) a += ' ';
  return a + g;
}

namespace {
constexpr int kTouchSlop = 18;
constexpr double kMaxFlick = 40.0;   // rows per second
struct TouchState {
  bool active = false, drag = false, caught = false;
  int x0 = 0, y0 = 0, ay = 0, last_y = 0;
  double pos0 = 0, last_t = 0, vel = 0;   // rows per second
} g_touch;

struct ListRef {
  Scroller* sc = nullptr;
  int* top = nullptr;
  int n = 0, max_top = 0;
  float pitch = 1;
  bool smooth = false, lib = false, ach = false;
};
bool touch_list(ListRef& r) {
  if (V.acct_open || save_open() || upd_open()) return false;
  if (V.screen == Screen::Library && V.filter_open) return false;
  if (V.screen == Screen::Library) {
    const int n = int(V.apps.size());
    if (!n) return false;
    r = {&V.lib_sc, &V.top_row, n, std::max(0, (n - 1) / V.cols + 1 - V.rows), row_pitch("grid", 260), V.lib_smooth, true};
    return true;
  }
  if (V.screen == Screen::Settings) {
    settings_load();
    const int n = int(settings_rows(V.set_page).size());
    r = {&V.set_sc, &V.set_top, n, std::max(0, n - V.set_shown), row_pitch("set-rows", 50), V.set_smooth, false};
    return n > 0;
  }
  if (V.screen == Screen::Ach) {
    const int n = int(V.ach_rows.size());
    r = {&V.ach_sc, &V.ach_top, n, std::max(0, n - V.ach_shown), row_pitch("ach-rows", 72), V.ach_smooth, false, true};
    return n > 0;
  }
  return false;
}

void list_follow(const ListRef& r, int top) {
  if (top == *r.top) return;
  *r.top = top;
  if (r.lib) lib_keep_sel();
  else if (r.ach) ach_keep_sel();
  else set_keep_sel(r.n);
  V.dirty = true;
}

int child_at(const char* id, Rml::Vector2f p) {
  Rml::Element* e = el(id);
  for (int i = 0; e && i < e->GetNumChildren(); i++)
    if (e->GetChild(i)->IsPointWithinElement(p)) return i;
  return -1;
}

uint32_t touch_tap(float x, float y) {
  const Rml::Vector2f p(x, y);
  if (Rml::Element* h = el("hints")) {
    int i = child_at("hints", p);
    if (i >= 0) return uint32_t(std::max(0, h->GetChild(i)->GetAttribute<int>("data-btn", 0)));
  }
  if (upd_open()) return 0;
  if (V.acct_open) {
    int i = child_at("acct-rows", p);
    if (i < 0) {
      Rml::Element* m = el("acct");
      if (m && !m->IsPointWithinElement(p)) {
        V.acct_open = false;
        V.dirty = true;
      }
      return 0;
    }
    if (i == V.acct_sel) return kBtnA;
    V.acct_sel = i;
    V.acct_confirm = false;
    V.dirty = true;
    return 0;
  }
  if (save_open()) {
    const int i = child_at("save-rows", p);
    if (i < 0) return 0;
    if (i == V.save_sel) return kBtnA;
    V.save_sel = i;
    V.dirty = true;
    return 0;
  }
  for (const char* id : {"avatar", "user"}) {
    Rml::Element* e = el(id);
    if (e && e->IsPointWithinElement(p) && acct_allowed() && V.screen != Screen::Busy) {
      acct_open_menu();
      return 0;
    }
  }
  if (V.screen == Screen::Library && V.filter_open) {
    int i = child_at("filter-rows", p);
    if (i < 0) {
      Rml::Element* f = el("filter");
      if (f && !f->IsPointWithinElement(p)) {
        V.filter_open = false;
        V.dirty = true;
      }
      return 0;
    }
    const int row = V.filter_top + i;
    if (row >= int(g_filter_rows.size()) || g_filter_rows[size_t(row)].kind == FilterRow::Header) return 0;
    if (row == V.filter_sel) return kBtnA;
    V.filter_sel = row;
    V.dirty = true;
  } else if (V.screen == Screen::Library) {
    int i = child_at("grid", p), first, last;
    window_range(first, last);
    if (i < 0 || first + i >= last) return 0;
    if (first + i == V.sel) return kBtnA;
    V.sel = first + i;
    V.dirty = true;
  } else if (V.screen == Screen::Settings && !V.set_confirm) {
    int i = child_at("set-rows", p);
    if (i < 0) return 0;
    if (V.set_view + i == V.set_sel) return kBtnA;
    V.set_sel = V.set_view + i;
    V.dirty = true;
  } else if (V.screen == Screen::Ach) {
    const int i = child_at("ach-rows", p);
    if (i < 0 || !ach_selectable(V.ach_view + i)) return 0;
    V.ach_sel = V.ach_view + i;
    V.dirty = true;
  }
  return 0;
}
}  // namespace

uint32_t ui_touch(int kind, int x, int y) {
  if (!g_ready || V.starting) return 0;
  TouchState& t = g_touch;
  const double now = now_s();
  ListRef r;
  if (kind == kTouchBegin) {
    interrupt_motion();
    t = TouchState();
    t.active = true;
    t.x0 = x;
    t.y0 = t.ay = t.last_y = y;
    t.last_t = now;
    if (touch_list(r)) {
      t.caught = r.sc->vel != 0;   // catches a coasting list
      r.sc->vel = 0;
    }
    return 0;
  }
  if (!t.active) return 0;
  if (kind == kTouchMove) {
    const bool has = touch_list(r);
    if (!t.drag && (std::abs(y - t.y0) > kTouchSlop || std::abs(x - t.x0) > kTouchSlop)) {
      t.drag = true;
      t.ay = t.last_y = y;
      t.last_t = now;
      t.pos0 = has ? (r.smooth ? r.sc->pos : double(*r.top)) : 0;
    }
    if (!t.drag || !has) return 0;
    const double p = std::clamp(t.pos0 - double(y - t.ay) / double(r.pitch), 0.0, double(r.max_top));
    if (r.smooth) {
      r.sc->drag = true;
      r.sc->pos = p;
      V.dirty = true;
    }
    list_follow(r, std::clamp(int(std::lround(p)), 0, r.max_top));
    const double dt = now - t.last_t;
    if (dt > 0.004) {   // recent moves weigh more
      const double v = -double(y - t.last_y) / double(r.pitch) / dt;
      t.vel = 0.7 * v + 0.3 * t.vel;
      t.last_t = now;
      t.last_y = y;
    }
    return 0;
  }
  t.active = false;
  if (t.drag) {
    if (touch_list(r)) {
      r.sc->drag = false;
      if (r.smooth && now - t.last_t < 0.1 && std::fabs(t.vel) > 2.0 * Scroller::kMinFlick)
        r.sc->vel = std::clamp(t.vel, -kMaxFlick, kMaxFlick);
      V.dirty = true;
    }
    return 0;
  }
  return t.caught ? 0 : touch_tap(float(t.x0), float(t.y0));
}

bool ui_start_update() {
  if (!g_ready || !el("upd-title")) return false;   // theme older than this popup
  upd_set(Upd::Checking);
  return true;
}

bool ui_take_restart() {
  const bool r = V.restart_req;
  V.restart_req = false;
  return r;
}

uint32_t ui_take_launch() {
  uint32_t a = V.launch_req;
  V.launch_req = 0;
  return a;
}

bool ui_take_play_pc() {
  const bool r = V.launch_pc;
  V.launch_pc = false;
  return r;
}

void ui_set_starting_title(const char* text) {
  set_text("start-title", text);
  V.dirty = true;
}

bool ui_ask_save(uint32_t appid) {
  if (!el("save-rows")) return false;
  V.save_play = appid;
  return true;
}

bool ui_take_play_unsynced() {
  const bool r = V.play_unsynced;
  V.play_unsynced = false;
  return r;
}

void ui_set_starting(uint32_t appid) {
  V.starting = appid;
  V.dirty = true;
  if (!appid) return;
  interrupt_motion();
  const AppEntry* a = find_app(appid);
  set_text("start-name", a ? a->name : "");
  auto it = V.covers.find(appid);
  const bool cover = it != V.covers.end() && it->second.state == CoverState::Ok;
  set_rml("start-cover", cover ? "<img src=\"cover:" + std::to_string(appid) + "\"/>" : "");
}

std::string ui_export_splash(uint32_t appid, const char* path) {
  std::remove(path);
  auto it = V.covers.find(appid);
  if (it != V.covers.end() && it->second.state == CoverState::Ok && it->second.grid.ok())
    if (FILE* f = std::fopen(path, "wb")) {
      const Pixels& p = it->second.grid;
      const uint32_t size[2] = {uint32_t(p.w), uint32_t(p.h)};
      std::fwrite("SGSP", 1, 4, f);
      std::fwrite(size, 1, sizeof size, f);
      std::fwrite(p.px, 1, p.bytes(), f);
      std::fclose(f);
    }
  const AppEntry* a = find_app(appid);
  return a ? a->name : std::string();
}

void ui_export_overlay() {
#ifdef __SWITCH__
  mkdir(SG_DIR "/overlay", 0777);
  auto size_of = [](const std::string& name) {
    struct stat st;
    return stat((SG_DIR "/overlay/" + name).c_str(), &st) == 0 ? size_t(st.st_size) : size_t(0);
  };
  // The game's process has no access to pl.
  static const PlSharedFontType kFonts[] = {PlSharedFontType_Standard, PlSharedFontType_ChineseSimplified,
                                            PlSharedFontType_ExtChineseSimplified, PlSharedFontType_ChineseTraditional,
                                            PlSharedFontType_KO};
  for (size_t i = 0; g_pl_open && i < sizeof kFonts / sizeof kFonts[0]; i++) {
    PlFontData fd;
    const std::string name = "font" + std::to_string(i) + ".ttf";
    if (R_FAILED(plGetSharedFontByType(&fd, kFonts[i])) || !fd.address || !fd.size || size_of(name) == fd.size) continue;
    logf("ui: achievements: %s (%u KB) %s", name.c_str(), unsigned(fd.size / 1024),
         overlay_file(name, fd.address, fd.size) ? "written" : "failed");
  }
  // Don't replace the user's own.
  if (!size_of("achievement.wav"))
    if (FILE* f = std::fopen("romfs:/overlay/achievement.wav", "rb")) {
      std::string wav(256 * 1024, 0);
      wav.resize(std::fread(&wav[0], 1, wav.size(), f));
      std::fclose(f);
      if (!wav.empty() && !overlay_file("achievement.wav", wav.data(), wav.size())) logf("ui: achievements: sound failed");
    }
#endif
}

void ui_shutdown() {
  if (!g_ready) return;
  Rml::Shutdown();   // releases textures, so the renderer must still exist
  g_ctx = nullptr;
  g_doc = nullptr;
  g_ready = false;
  V.covers.clear();
  V.hero.reset();
  V.hero_appid = 0;
  V.avatar_serial++;   // the textures went with RmlUi
  g_toast_sig = "-";
  g_toast_inline = false;
#ifdef __SWITCH__
  if (g_pl_open) plExit();
  g_pl_open = false;
#endif
}
