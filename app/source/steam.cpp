// The QR calls use the core's internal cm_call, the public API only has the password flow.
#include "steam.h"
#include <algorithm>
#include <cctype>
#include <cerrno>
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#include <dirent.h>
#include <map>
#include <sys/stat.h>
#include <unistd.h>
#include <sys/statvfs.h>
#include <switch.h>
#include "ach_io.h"
#include "saves.h"
#include "steamcore.h"
#include "cm.h"
#include "https.h"
#include "cdn_http.h"
#include "dlc.h"
#include "i18n.h"
#include "kv.h"
#include "offline.h"
#include "pc.h"
#include "update.h"

namespace {
std::mutex g_log_mu;
FILE* g_log;

// Must match the name the core sends at logon.
const char* kDevice = "SteamgratorPC";

bool sleep_or_quit(Shared& sh, int ms, bool* interrupt = nullptr) {
  for (int t = 0; t < ms; t += 50) {
    if (sh.quit) return false;
    if (interrupt) {
      std::lock_guard<std::mutex> l(sh.mu);
      if (*interrupt) return true;
    }
    struct timespec ts = {0, 50 * 1000 * 1000};
    nanosleep(&ts, nullptr);
  }
  return !sh.quit;
}

void set_message(Shared& sh, const std::string& m, bool error = true) {
  std::lock_guard<std::mutex> l(sh.mu);
  sh.message = m;
  sh.message_error = error;
  sh.gen++;
}

bool load_token_file(const std::string& path, std::string& account, std::string& token) {
  account.clear();
  token.clear();
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  char a[256] = {}, t[4096] = {};
  bool ok = std::fgets(a, sizeof a, f) && std::fgets(t, sizeof t, f);
  std::fclose(f);
  if (!ok) return false;
  a[std::strcspn(a, "\r\n")] = 0;
  t[std::strcspn(t, "\r\n")] = 0;
  account = a;
  token = t;
  return !account.empty() && !token.empty();
}

bool load_token(std::string& account, std::string& token) { return load_token_file(SG_TOKEN_FILE, account, token); }

bool write_token_file(const std::string& path, const std::string& account, const std::string& token) {
  std::string tmp = path + ".new";
  FILE* f = std::fopen(tmp.c_str(), "wb");
  if (!f) return false;
  bool ok = std::fprintf(f, "%s\n%s\n", account.c_str(), token.c_str()) > 0;
  ok = std::fclose(f) == 0 && ok;
  if (!ok) { std::remove(tmp.c_str()); return false; }
  std::remove(path.c_str());   // FAT/exFAT rename doesn't replace
  return std::rename(tmp.c_str(), path.c_str()) == 0;
}

// It becomes a file name.
bool account_name_ok(const std::string& a) {
  if (a.empty() || a.size() > 64 || a[0] == '.') return false;
  for (char c : a)
    if (!std::isalnum((unsigned char)c) && c != '_' && c != '-' && c != '.') return false;
  return true;
}

std::string account_file(const std::string& account) { return std::string(SG_ACCOUNTS_DIR) + "/" + account + ".token"; }

bool save_token(const std::string& account, const std::string& token) {
  mkdir(SG_DIR, 0777);
  if (account_name_ok(account)) {
    mkdir(SG_ACCOUNTS_DIR, 0777);
    write_token_file(account_file(account), account, token);
  }
  return write_token_file(SG_TOKEN_FILE, account, token);
}

// Adds the active one if missing, for logins older than the list.
std::vector<std::string> saved_accounts() {
  std::string acct, tok;
  struct stat st;
  if (load_token(acct, tok) && account_name_ok(acct) && stat(account_file(acct).c_str(), &st) != 0) {
    mkdir(SG_ACCOUNTS_DIR, 0777);
    write_token_file(account_file(acct), acct, tok);
  }
  std::vector<std::string> v;
  if (DIR* d = opendir(SG_ACCOUNTS_DIR)) {
    while (struct dirent* e = readdir(d)) {
      std::string n = e->d_name;
      if (n.size() <= 6 || n.compare(n.size() - 6, 6, ".token") != 0) continue;
      n.resize(n.size() - 6);
      if (account_name_ok(n)) v.push_back(n);
    }
    closedir(d);
  }
  std::sort(v.begin(), v.end());
  return v;
}

void publish_accounts(Shared& sh) {
  std::vector<std::string> v = saved_accounts();
  std::lock_guard<std::mutex> l(sh.mu);
  sh.saved_accounts.swap(v);
  sh.gen++;
}

std::string avatar_path(uint64_t steamid, const char* ext) {
  return std::string(SG_AVATAR_DIR) + "/" + std::to_string((unsigned long long)steamid) + ext;
}

bool avatar_publish(Shared& sh, const uint8_t* d, size_t n) {
  Pixels small, big;
  const bool ok = d && n && avatar_decode(d, n, kAvatarSmall, small) && avatar_decode(d, n, kAvatarBig, big);
  if (!ok) {
    small.reset();
    big.reset();
  }
  std::lock_guard<std::mutex> l(sh.mu);
  sh.avatar_small = static_cast<Pixels&&>(small);
  sh.avatar_big = static_cast<Pixels&&>(big);
  sh.avatar_gen++;
  sh.gen++;
  return ok || !d;
}

void avatar_meta_save(uint64_t steamid, const std::string& hash, const std::string& name) {
  mkdir(SG_DIR "/cache", 0777);
  mkdir(SG_AVATAR_DIR, 0777);
  const std::string p = avatar_path(steamid, ".txt"), tmp = p + ".new";
  if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
    bool ok = std::fprintf(f, "%s\n%s\n", hash.c_str(), name.c_str()) >= 0;
    ok = std::fclose(f) == 0 && ok;
    std::remove(p.c_str());
    if (!ok || std::rename(tmp.c_str(), p.c_str()) != 0) std::remove(tmp.c_str());
  }
}

std::string to_hex(const std::string& b) {
  static const char k[] = "0123456789abcdef";
  std::string h;
  for (unsigned char c : b) {
    h += k[c >> 4];
    h += k[c & 15];
  }
  return h;
}

// Anything else (network, rate limit) keeps the token.
bool token_rejected(const char* err) {
  if (!std::strcmp(err, "bad token")) return true;
  int er = 0;
  if (std::sscanf(err, "logon eresult %d", &er) != 1) return false;
  switch (er) {
    case 5:    // InvalidPassword
    case 8:    // InvalidParam
    case 15:   // AccessDenied
    case 18:   // AccountNotFound
    case 27:   // Expired
    case 65:   // InvalidLoginAuthCode
    case 88:   // TwoFactorCodeMismatch
      return true;
    default:
      return false;
  }
}

bool installed(uint32_t appid) {
  char p[160];
  std::snprintf(p, sizeof p, SG_LIBRARY_DIR "/%u/appmanifest_%u.acf", appid, appid);
  struct stat st;
  return stat(p, &st) == 0;
}

std::string app_dir(uint32_t appid) { return std::string(SG_LIBRARY_DIR) + "/" + std::to_string(appid); }
std::string app_acf(uint32_t appid) { return app_dir(appid) + "/appmanifest_" + std::to_string(appid) + ".acf"; }

bool remote_entry(uint32_t appid) {
  char v[8] = {};
  return installed(appid) && sc_acf_get(app_dir(appid).c_str(), appid, "sg_remote", v, sizeof v) > 0 && v[0] == '1';
}
void fill_installed(AppEntry& e) {
  e.installed = installed(e.appid);
  e.remote = e.installed && remote_entry(e.appid);
}

// Runs before the other threads start, they need the proxy.
constexpr int kFindStartMs = 6000;   // more than the PC's 4 s announcement interval
std::mutex g_proxy_mu;
std::atomic<int> g_proxy_gen{0};     // bumped when the proxy changes, failed connections are worth retrying
std::string g_proxy_configured;
bool g_proxy_read = false;
void pc_publish(Shared& sh, const PcInfo& pc, std::map<uint32_t, PcGame>* games) {
  std::lock_guard<std::mutex> l(sh.mu);
  const bool same = sh.pc.ip == pc.ip && sh.pc.lib == pc.lib && sh.pc.name == pc.name;
  bool same_games = true;
  if (games) {
    same_games = sh.pc_games.size() == games->size();
    for (auto a = sh.pc_games.begin(), b = games->begin(); same_games && a != sh.pc_games.end(); ++a, ++b)
      same_games = a->first == b->first && a->second.build == b->second.build;
  }
  if (same && same_games) return;
  sh.pc = pc;
  if (games) sh.pc_games.swap(*games);
  sh.pc_gen++;
  sh.gen++;
}
void use_proxy(Shared& sh, const PcInfo& pc, bool log) {
  std::lock_guard<std::mutex> l(g_proxy_mu);
  const char* now = std::getenv("STEAMGRATOR_PROXY");
  if (!g_proxy_read) {
    g_proxy_configured = now ? now : "";
    g_proxy_read = true;
  }
  const std::string use = pc_pick_proxy(g_proxy_configured, pc);
  const bool changed = use != (now ? now : "");
  if (changed) {
    if (use.empty()) unsetenv("STEAMGRATOR_PROXY");
    else setenv("STEAMGRATOR_PROXY", use.c_str(), 1);
    g_proxy_gen++;
  }
  const std::string from = pc.ok() && use == pc.ip + ":" + std::to_string(pc.http) ? pc.how : "configured: proxy.txt or this build";
  if (changed || log) sg_log(sh, "proxy in use: %s", use.empty() ? "(none: direct connection)" : (use + " (" + from + ")").c_str());
}
std::string pc_saved_ip() {
  char line[64] = "";
  if (FILE* f = std::fopen(SG_PC_IP_FILE, "r")) {
    if (!std::fgets(line, sizeof line, f)) line[0] = 0;
    std::fclose(f);
  }
  line[std::strcspn(line, "\r\n")] = 0;
  return pc_parse_ip(line);
}
void pc_save_ip(const std::string& ip) {
  if (ip == pc_saved_ip()) return;
  if (FILE* f = std::fopen(SG_PC_IP_FILE, "w")) {
    std::fprintf(f, "%s\n", ip.c_str());
    std::fclose(f);
  }
}
void pc_setup(Shared& sh, bool screen = false) {
  PcInfo pc;
  std::string typed;
  bool found = false;
  auto take_typed = [&] {
    std::lock_guard<std::mutex> l(sh.mu);
    typed.swap(sh.pc_ip_typed);
    sh.pc_ip_typed.clear();
    return !typed.empty();
  };
  auto quit = [&] { return sh.quit.load(); };
  if (screen) {
    sh.skip_pc = false;
    sh.set_phase(Phase::FindingPc);
    take_typed();
  }
  for (;;) {
    const uint64_t t0 = mono_ms();
    std::string asked;
    if (!typed.empty()) {
      pc_save_ip(typed);   // ask it first next time, even if it doesn't answer now
      found = pc_at(pc, typed, 2000, quit);
      if (found) {   // the user's choice wins over the configured one
        std::lock_guard<std::mutex> l(g_proxy_mu);
        g_proxy_configured.clear();
        g_proxy_read = true;
      } else {
        sg_log(sh, "pc: nothing answered at %s (typed)", typed.c_str());
        set_message(sh, trf("pc.ip.none", {typed}));
      }
    }
    if (!found) {
      const std::string last = pc_saved_ip();
      found = pc_find(pc, screen ? kFindStartMs : 1500, [&] { return sh.quit || (screen && (sh.skip_pc || sh.pc_typing)); }, last, &asked);
      if (!found && !sh.quit && !sh.skip_pc && !sh.pc_typing && screen) found = pc_at(pc, last, 1, quit);
    }
    const unsigned long long ms = mono_ms() - t0;
    if (found) sg_log(sh, "pc: %s at %s (proxy %d, library %d), %llu ms; %s", pc.name.c_str(), pc.ip.c_str(), pc.http, pc.lib, ms, pc.how);
    else sg_log(sh, "pc: no Steamgrator Proxy answered on the network in %llu ms%s; asked %s", ms,
                screen && sh.skip_pc ? " (skipped)" : "", asked.c_str());
    if (!screen) break;
    const bool typing = sh.pc_typing;
    while (sh.pc_typing && !sh.quit) svcSleepThread(50000000ll);
    typed.clear();
    if (sh.quit) break;
    if (take_typed()) {
      found = false;
      pc = PcInfo();
      continue;
    }
    if (!typing || found || sh.skip_pc) break;
  }
  if (found) {
    pc_save_ip(pc.ip);
    pc_publish(sh, pc, nullptr);
  }
  use_proxy(sh, pc, true);
  if (screen) sh.set_phase(Phase::Connecting);
}

std::string lower(std::string s);
void find_exes(Shared& sh, uint32_t appid) {
  char dir[512] = {}, exe[512] = {};
  sc_acf_get(app_dir(appid).c_str(), appid, "installdir", dir, sizeof dir);
  sc_acf_get(app_dir(appid).c_str(), appid, "sg_exe", exe, sizeof exe);
  for (char* p = exe; *p; p++)
    if (*p == '\\') *p = '/';
  std::vector<std::string> found;
  auto add = [&](const std::string& path) {
    if (path.size() > 4 && lower(path.substr(path.size() - 4)) == ".exe" && path.find('"') == std::string::npos) found.push_back(path);
  };
  bool failed = false;
  if (remote_entry(appid)) {
    PcInfo pc;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      pc = sh.pc;
    }
    PcClient c;
    std::vector<PcFile> files;
    std::string err;
    c.wait_ms = 2500;
    failed = !pc.lib || !c.open(pc.ip, pc.lib) || !c.tree(appid, files, err);
    for (const PcFile& f : files)
      if (!f.dir) add(f.path);
  } else if (dir[0]) {
    const std::string root = app_dir(appid) + "/common/" + dir;
    std::vector<std::string> todo{""};
    while (!todo.empty() && !sh.quit) {
      const std::string sub = todo.back();
      todo.pop_back();
      DIR* d = opendir((sub.empty() ? root : root + "/" + sub).c_str());
      if (!d) continue;
      while (dirent* e = readdir(d)) {
        const std::string name = e->d_name, path = sub.empty() ? name : sub + "/" + name;
        if (name == "." || name == "..") continue;
        struct stat st;
        const bool is_dir = e->d_type == DT_DIR || (e->d_type == DT_UNKNOWN && stat((root + "/" + path).c_str(), &st) == 0 && S_ISDIR(st.st_mode));
        if (is_dir) todo.push_back(path);
        else add(path);
      }
      closedir(d);
    }
  }
  auto depth = [](const std::string& p) { return std::count(p.begin(), p.end(), '/'); };
  std::sort(found.begin(), found.end(), [&](const std::string& a, const std::string& b) {
    const auto da = depth(a), db = depth(b);
    return da != db ? da < db : lower(a) < lower(b);
  });
  if (found.size() > 300) found.resize(300);
  sg_log(sh, "executables of %u: %zu%s", appid, found.size(), failed ? " (the PC did not answer)" : "");
  std::lock_guard<std::mutex> l(sh.mu);
  sh.exe_for = appid;
  sh.exes.swap(found);
  sh.exe_default = exe;
  sh.exe_failed = failed;
  if (sh.exe_want == appid) sh.exe_want = 0;
  sh.exe_gen++;
  sh.gen++;
}
bool exe_wait(Shared& sh, int ms) {
  for (const uint64_t t0 = mono_ms(); mono_ms() - t0 < uint64_t(ms);) {
    uint32_t want;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      want = sh.exe_want;
    }
    if (want) find_exes(sh, want);
    if (!sleep_or_quit(sh, 100)) return false;
  }
  return true;
}

// Own thread, a PC that went away takes seconds to time out.
void pc_thread(void* arg) {
  Shared& sh = *static_cast<Shared*>(arg);
  int missed = 0;
  while (!sh.quit) {
    PcInfo pc;
    bool busy;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      pc = sh.pc;
      busy = sh.phase == Phase::Installing;   // the download needs the network
    }
    if (busy) {
      exe_wait(sh, 1000);
      continue;
    }
    if ((!pc.ok() || missed) && pc_find(pc, 5000, [&] { return sh.quit.load(); }, pc_saved_ip())) {
      pc_save_ip(pc.ip);
      const int gen = g_proxy_gen;
      use_proxy(sh, pc, false);
      if (gen != g_proxy_gen) {
        std::lock_guard<std::mutex> l(sh.mu);
        if (sh.phase == Phase::Error) sh.req_retry = true;
      }
    }
    if (pc.ok()) {
      std::map<uint32_t, PcGame> games;
      std::string err;
      PcClient c;
      c.wait_ms = 2500;   // the app waits for this thread to leave
      const bool ok = pc.lib && c.open(pc.ip, pc.lib) && c.list(games, err);
      if (ok || !pc.lib) {
        missed = 0;
        pc_publish(sh, pc, &games);
      } else if (++missed == 2) {   // one miss may be just a hiccup
        sg_log(sh, "pc: %s no longer answers", pc.name.c_str());
        games.clear();
        pc_publish(sh, PcInfo(), &games);
        missed = 0;
      }
    }
    exe_wait(sh, missed ? 1000 : pc.ok() ? 20000 : 5000);
  }
}

bool remove_tree(const std::string& dir, uint64_t& files, Shared& sh) {
  bool ok = true;
  if (DIR* d = opendir(dir.c_str())) {
    while (struct dirent* e = readdir(d)) {
      if (sh.quit) { ok = false; break; }
      if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..")) continue;
      std::string p = dir + "/" + e->d_name;
      struct stat st;
      if (stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) ok = remove_tree(p, files, sh) && ok;
      else if (unlink(p.c_str()) == 0) files++;
      else ok = false;
    }
    closedir(d);
  }
  return rmdir(dir.c_str()) == 0 && ok;
}

std::string lower(std::string s) {
  for (char& c : s) c = char(std::tolower((unsigned char)c));
  return s;
}

bool read_text_file(const std::string& path, std::string& out, size_t max) {
  out.clear();
  FILE* f = std::fopen(path.c_str(), "rb");
  if (!f) return false;
  char buf[4096];
  size_t n;
  bool ok = true;
  while ((n = std::fread(buf, 1, sizeof buf, f)) > 0) {
    if (out.size() + n > max) {
      ok = false;
      break;
    }
    out.append(buf, n);
  }
  std::fclose(f);
  if (!ok) out.clear();
  return ok;
}

// Same flags as the official client.
constexpr uint32_t kPersonaFlags = 1 | 2 | 4 | 8 | 16 | 64 | 128 | 256 | 512 | 1024 | 4096;

#define SG_COLLECTIONS_FILE SG_DIR "/cache/collections.txt"

void load_collections(Shared& sh) {
  std::string text;
  std::vector<UserCollection> v;
  if (!read_text_file(SG_COLLECTIONS_FILE, text, 4u << 20)) return;
  const int bad = collections_load(text, v);
  if (bad) sg_log(sh, "collections: %d bad lines in " SG_COLLECTIONS_FILE " ignoradas", bad);
  std::lock_guard<std::mutex> l(sh.mu);
  sh.collections.swap(v);
  sh.collections_gen++;
  sh.gen++;
}

enum { kFail = 0, kOk = 1, kQuit = -1, kLost = -2 };

struct Worker {
  Shared& sh;
  sc_session* s = nullptr;
  std::string account, token;
  bool offline = false;
  bool net_down = false;  // network failure, not a refused logon

  explicit Worker(Shared& x) : sh(x) {}
  ~Worker() { if (s) sc_close(s); }

  bool stopping() const { return sh.quit || sh.leave; }
  bool nap(int ms, bool* interrupt = nullptr) {
    for (int t = 0; t < ms; t += 50) {
      if (stopping()) return false;
      if (interrupt) {
        std::lock_guard<std::mutex> l(sh.mu);
        if (*interrupt) return true;
      }
      struct timespec ts = {0, 50 * 1000 * 1000};
      nanosleep(&ts, nullptr);
    }
    return !stopping();
  }

  // The official client also logs off when it signs out.
  void logoff() {
    if (!s || s->dead || offline || !sc_steamid(s)) return;
    cm_send(*s, 706, pb::Writer());
    sg_log(sh, "logoff sent (%s)", account.c_str());
  }

  uint64_t me = 0;
  std::string avatar_hash;
  std::string persona_name;
  int persona_asks = 0;
  uint64_t persona_asked_ms = 0;
  bool persona_done = false;

  void persona_start(uint64_t steamid) {
    if (!steamid || steamid == me) return;
    me = steamid;
    persona_done = false;
    persona_asks = 0;
    persona_asked_ms = 0;
    avatar_hash.clear();
    persona_name.clear();
    std::string meta;
    if (read_text_file(avatar_path(me, ".txt"), meta, 4096)) {
      size_t nl = meta.find('\n');
      avatar_hash = meta.substr(0, nl);
      if (nl != std::string::npos) {
        persona_name = meta.substr(nl + 1);
        persona_name.resize(std::strcspn(persona_name.c_str(), "\r\n"));
      }
      avatar_hash.resize(std::strcspn(avatar_hash.c_str(), "\r\n"));
    }
    if (persona_name.empty()) {
      char p[256] = {};
      if (sc_offline_persona(account.c_str(), p, sizeof p) > 0) persona_name = p;
    }
    uint8_t* data = nullptr;
    size_t size = 0;
    bool shown = false;
    if (!avatar_hash.empty() && read_file_bounded(avatar_path(me, ".jpg").c_str(), 1u << 20, &data, &size)) {
      shown = avatar_publish(sh, data, size);
      std::free(data);
    }
    if (!shown) {
      avatar_publish(sh, nullptr, 0);
      if (!avatar_hash.empty()) avatar_hash.clear();
    }
    sg_log(sh, "avatar: %s (steamid %llu)%s", shown ? "from the cache" : "no cache", (unsigned long long)me,
           persona_name.empty() ? "" : ", name from the cache");
    std::lock_guard<std::mutex> l(sh.mu);
    sh.steamid = me;
    sh.persona = persona_name;
    sh.gen++;
  }

  // Three tries, 15 s apart.
  void persona_ask() {
    if (persona_done || !me || offline) return;
    const uint64_t now = mono_ms();
    if (persona_asked_ms && now - persona_asked_ms < 15000) return;
    if (persona_asks >= 3) {
      persona_done = true;
      sg_log(sh, "avatar: Steam did not answer the profile; keeping the cached one");
      return;
    }
    persona_asks++;
    persona_asked_ms = now;
    pb::Writer w;
    w.u(1, kPersonaFlags);
    w.fixed64(2, me);
    if (!cm_send(*s, 815, w)) s->dead = true;
  }

  void on_persona_state(const CmMsg& m) {
    if (!me) return;
    pb::Reader r(m.body.data(), m.body.size());
    while (r.next()) {
      if (r.field != 2 || r.wt != 2) continue;
      pb::Reader fr(r.data, r.len);
      uint64_t id = 0;
      std::string name, hash;
      bool has_hash = false;
      while (fr.next()) {
        if (fr.field == 1) id = fr.v;
        else if (fr.field == 15 && fr.wt == 2) name = fr.str();
        else if (fr.field == 31 && fr.wt == 2) {
          hash.assign(reinterpret_cast<const char*>(fr.data), fr.len);
          has_hash = true;
        }
      }
      if (id != me) continue;
      persona_done = true;
      if (!name.empty() && name != persona_name) {
        persona_name = name;
        offline_set_persona(account, me, name);
        std::lock_guard<std::mutex> l(sh.mu);
        sh.persona = name;
        sh.gen++;
      }
      if (!has_hash) {
        avatar_meta_save(me, avatar_hash, persona_name);
        continue;
      }
      std::string h = to_hex(hash);
      if (h.find_first_not_of('0') == std::string::npos || h == std::string(40, 'f') ||
          h == "fef49e7fa7e1997310d705b2a6158ff8dc1cdfeb")
        h.clear();   // Steam's blank avatar, show the initial instead
      avatar_fetch(h);
    }
  }

  void avatar_fetch(const std::string& h) {
    struct stat st;
    if (h == avatar_hash && (h.empty() || stat(avatar_path(me, ".jpg").c_str(), &st) == 0)) {
      avatar_meta_save(me, avatar_hash, persona_name);
      return;
    }
    if (h.empty()) {
      std::remove(avatar_path(me, ".jpg").c_str());
      avatar_hash.clear();
      avatar_meta_save(me, "", persona_name);
      avatar_publish(sh, nullptr, 0);
      sg_log(sh, "avatar: the account has none");
      return;
    }
    HttpRequest rq;
    rq.host = "avatars.steamstatic.com";
    rq.path = "/" + h + "_full.jpg";
    std::vector<uint8_t> body;
    std::string err;
    const uint64_t t0 = mono_ms();
    const int status = http_request(rq, body, err, 20000);
    if (status != 200 || body.empty() || body.size() > (1u << 20)) {
      sg_log(sh, "avatar %s: %s; keeping the cached one", h.c_str(), status < 0 ? err.c_str() : ("HTTP " + std::to_string(status)).c_str());
      return;
    }
    if (!avatar_publish(sh, body.data(), body.size())) {
      sg_log(sh, "avatar %s: invalid image (%zu bytes)", h.c_str(), body.size());
      return;
    }
    mkdir(SG_DIR "/cache", 0777);
    mkdir(SG_AVATAR_DIR, 0777);
    const std::string p = avatar_path(me, ".jpg"), tmp = p + ".new";
    bool saved = false;
    if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
      saved = std::fwrite(body.data(), 1, body.size(), f) == body.size();
      saved = std::fclose(f) == 0 && saved;
      std::remove(p.c_str());   // FAT/exFAT rename doesn't replace
      saved = saved && std::rename(tmp.c_str(), p.c_str()) == 0;
      if (!saved) std::remove(tmp.c_str());
    }
    sg_log(sh, "avatar: new from the network (%s, %zu bytes, %llu ms)%s", h.c_str(), body.size(),
           (unsigned long long)(mono_ms() - t0), saved ? ", saved to the cache" : ", could not save it to the cache");
    avatar_hash = saved ? h : "";
    avatar_meta_save(me, avatar_hash, persona_name);
  }

  bool connect() {
    if (s) sc_close(s);
    bool typed;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      typed = !sh.pc_ip_typed.empty();
    }
    if (typed) pc_setup(sh, true);
    s = sc_open();
    sh.set_phase(Phase::Connecting);
    sg_log(sh, "connecting to Steam...");
    net_down = false;
    if (sc_connect(s, "auto", 0)) return true;
    net_down = true;
    pc_setup(sh);   // the PC's address may have changed
    set_message(sh, trf("msg.no_connection", {sc_error(s)}));
    sg_log(sh, "connection failed: %s", sc_error(s));
    return false;
  }

  int qr_login() {
    for (int attempt = 0; !stopping(); attempt++) {
      pb::Writer dd;
      dd.str(1, kDevice);
      dd.u(2, 1);    // SteamClient
      dd.u(3, 16);   // Windows 10
      pb::Writer b;
      b.msg(3, dd);         // device_details
      b.str(4, "Client");   // website_id
      CmMsg r;
      if (!cm_call(*s, "Authentication.BeginAuthSessionViaQR#1", b, false, r)) {
        sg_log(sh, "BeginAuthSessionViaQR: %s", s->err.c_str());
        return s->dead ? kLost : kFail;
      }
      if (r.eresult != 1) {
        set_message(sh, trf("msg.qr_refused", {std::to_string(r.eresult)}));
        sg_log(sh, "BeginAuthSessionViaQR eresult %d", r.eresult);
        return kFail;
      }
      uint64_t client_id = 0;
      std::string url, request_id;
      float interval = 5.0f;
      pb::Reader rd(r.body.data(), r.body.size());
      while (rd.next()) {
        if (rd.field == 1) client_id = rd.v;
        else if (rd.field == 2) url = rd.str();
        else if (rd.field == 3) request_id = rd.str();
        else if (rd.field == 4 && rd.wt == 5) { uint32_t u = uint32_t(rd.v); std::memcpy(&interval, &u, 4); }
      }
      if (url.empty() || request_id.empty()) { set_message(sh, tr("msg.qr_no_url")); return kFail; }
      if (!(interval >= 1.0f && interval <= 30.0f)) interval = 5.0f;
      {
        std::lock_guard<std::mutex> l(sh.mu);
        sh.qr_url = url;
        sh.req_new_qr = false;
        sh.message = attempt ? tr("msg.qr_new") : "";
        sh.message_error = false;
        sh.phase = Phase::Qr;
        sh.gen++;
      }
      sg_log(sh, "sign-in QR ready (%s)", url.c_str());

      bool restart = false;
      while (!restart) {
        if (!nap(int(interval * 1000), &sh.req_new_qr)) return kQuit;
        {
          std::lock_guard<std::mutex> l(sh.mu);
          if (sh.req_new_qr) { restart = true; break; }
        }
        pb::Writer p;
        p.u(1, client_id);
        p.bytes(2, request_id.data(), request_id.size());
        if (!cm_call(*s, "Authentication.PollAuthSessionStatus#1", p, false, r)) {
          sg_log(sh, "PollAuthSessionStatus: %s", s->err.c_str());
          return s->dead ? kLost : kFail;
        }
        if (r.eresult != 1) {
          sg_log(sh, "QR session ended (eresult %d), making another", r.eresult);
          restart = true;
          break;
        }
        std::string new_url, refresh, name;
        bool interacted = false;
        pb::Reader pr(r.body.data(), r.body.size());
        while (pr.next()) {
          if (pr.field == 1 && pr.v) client_id = pr.v;
          else if (pr.field == 2) new_url = pr.str();
          else if (pr.field == 3) refresh = pr.str();
          else if (pr.field == 5) interacted = pr.v != 0;
          else if (pr.field == 6) name = pr.str();
        }
        if (!new_url.empty()) {
          std::lock_guard<std::mutex> l(sh.mu);
          sh.qr_url = new_url;
          sh.gen++;
        }
        if (!refresh.empty()) {
          if (name.empty()) { set_message(sh, tr("msg.no_account_name")); return kFail; }
          account = name;
          token = refresh;
          if (!save_token(account, token)) sg_log(sh, "warning: could not write %s", SG_TOKEN_FILE);
          sg_log(sh, "sign-in approved: %s", account.c_str());
          return kOk;
        }
        if (interacted) {
          std::lock_guard<std::mutex> l(sh.mu);
          if (sh.message.empty()) { sh.message = tr("msg.qr_read"); sh.message_error = false; sh.gen++; }
        }
      }
    }
    return kQuit;
  }

  int establish() {
    for (int lost = 0; !stopping();) {
      if (!connect()) return kFail;
      if (!token.empty()) {
        sh.set_phase(Phase::LoggingOn);
        sg_log(sh, "logging on as %s...", account.c_str());
        if (sc_logon_token(s, account.c_str(), token.c_str())) {
          {
            std::lock_guard<std::mutex> l(sh.mu);
            sh.account = account;
            sh.gen++;
          }
          // sg_log takes sh.mu, which is not recursive.
          sg_log(sh, "logged on: %s (steamid %llu)", account.c_str(), (unsigned long long)sc_steamid(s));
          return kOk;
        }
        std::string err = sc_error(s);
        sg_log(sh, "logon failed: %s", err.c_str());
        if (!token_rejected(err.c_str())) { set_message(sh, trf("msg.logon_failed", {err})); return kFail; }
        token.clear();   // kept on the SD until a new one replaces it
        continue;        // the CM may close a refused connection
      }
      int q = qr_login();
      if (q == kOk) continue;
      if (q == kLost && ++lost < 3) continue;
      if (q == kLost) set_message(sh, trf("msg.qr_lost", {s->err}));
      return q == kQuit ? kQuit : kFail;
    }
    return kQuit;
  }

  bool fetch_library() {
    sh.set_phase(Phase::FetchingLibrary);
    sg_log(sh, "reading the library...");
    mkdir(SG_DIR "/cache", 0777);
    sc_library_cache(s, SG_DIR "/cache/library.txt");
    if (!sc_library_fetch(s)) {
      set_message(sh, trf("msg.library_failed", {sc_error(s)}));
      sg_log(sh, "library failed: %s", sc_error(s));
      return false;
    }
    std::vector<AppEntry> apps;
    bool has480 = false;
    for (int i = 0; i < sc_library_count(s); i++) {
      AppEntry e;
      e.appid = sc_library_appid(s, i);
      e.name = sc_library_name(s, i);
      e.type = lower(sc_library_type(s, i));
      if (e.type != "game" && e.type != "application" && e.type != "tool" && e.type != "demo" && e.type != "beta") continue;
      if (e.name.empty()) e.name = "app " + std::to_string(e.appid);
      fill_installed(e);
      has480 |= e.appid == 480;
      apps.push_back(e);
    }
    std::sort(apps.begin(), apps.end(), [](const AppEntry& a, const AppEntry& b) { return lower(a.name) < lower(b.name); });
    // Spacewar, our test app, goes first.
    std::stable_partition(apps.begin(), apps.end(), [](const AppEntry& a) { return a.appid == 480; });
    if (!has480) {   // Steam checks the license at install time
      AppEntry e;
      e.appid = 480;
      e.name = "Spacewar";
      e.type = "game";
      fill_installed(e);
      apps.insert(apps.begin(), e);
    }
    sg_log(sh, "library: %d apps (%zu listed), %d without Steam data yet", sc_library_count(s), apps.size(), sc_library_missing(s));
    std::lock_guard<std::mutex> l(sh.mu);
    sh.apps.swap(apps);
    sh.apps_gen++;
    sh.phase = Phase::Library;
    sh.gen++;
    return true;
  }

  // A failure keeps the cached ones, it must not stop the library.
  void fetch_collections() {
    pb::Writer q, ver;
    ver.u(1, 1);   // enamespace: library
    ver.u(2, 0);   // version: everything
    q.msg(1, ver);
    CmMsg r;
    if (!cm_call(*s, "CloudConfigStore.Download#1", q, true, r) || r.eresult != 1) {
      sg_log(sh, "collections: CloudConfigStore.Download failed (eresult %d); keeping the cached ones", r.eresult);
      return;
    }
    std::vector<UserCollection> got;
    int dynamic_or_bad = 0, deleted = 0;
    pb::Reader rd(r.body.data(), r.body.size());
    while (rd.next()) {
      if (rd.field != 1 || rd.wt != 2) continue;   // CCloudConfigStore_NamespaceData
      pb::Reader nd(rd.data, rd.len);
      uint64_t ns = 0;
      std::vector<std::pair<std::string, std::string>> entries;
      while (nd.next()) {
        if (nd.field == 1 && nd.wt == 0) ns = nd.v;
        if (nd.field != 3 || nd.wt != 2) continue;   // CCloudConfigStore_Entry: key 1, is_deleted 2, value 3
        pb::Reader en(nd.data, nd.len);
        std::string key, value;
        bool del = false;
        while (en.next()) {
          if (en.field == 1 && en.wt == 2) key = en.str();
          else if (en.field == 2 && en.wt == 0) del = en.v != 0;
          else if (en.field == 3 && en.wt == 2) value = en.str();
        }
        if (key.rfind("user-collections.", 0) != 0) continue;
        if (del) {
          deleted++;
          continue;
        }
        entries.push_back({key, value});
      }
      if (ns != 1) continue;
      for (auto& e : entries) {
        UserCollection c;
        if (collection_parse(e.first, e.second, c)) got.push_back(std::move(c));
        else dynamic_or_bad++;
      }
    }
    sg_log(sh, "collections: %zu from Steam (%d dynamic/unreadable, %d deleted)", got.size(), dynamic_or_bad, deleted);
    mkdir(SG_DIR "/cache", 0777);
    const std::string tmp = SG_COLLECTIONS_FILE ".new";
    if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
      const std::string text = collections_to_text(got);
      const bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
      if (std::fclose(f) == 0 && ok) {
        std::remove(SG_COLLECTIONS_FILE);   // FAT/exFAT rename doesn't replace
        std::rename(tmp.c_str(), SG_COLLECTIONS_FILE);
      } else {
        std::remove(tmp.c_str());
      }
    }
    std::lock_guard<std::mutex> l(sh.mu);
    sh.collections.swap(got);
    sh.collections_gen++;
    sh.gen++;
  }

  struct Progress { Shared* sh; sc_session* s; };
  static void on_progress(uint64_t done, uint64_t total, void* u) {
    Progress* p = static_cast<Progress*>(u);
    p->sh->done = done;
    p->sh->total = total;
    if (p->sh->cancel || p->sh->quit || p->sh->leave) p->s->dead = true;   // sc_abort would close the socket under the core
  }

  std::string pc_reason(const std::string& err) {
    if (err == "nogame") return tr("pc.no_game");
    if (err == "changed" || err == "nofile") return tr("pc.changed");
    if (err.compare(0, 6, "write ") == 0) return trf("launch.cannot_write", {err.substr(6)});
    if (err == "network") return tr("pc.not_found");
    return trf("pc.failed", {err});
  }
  bool pc_open(PcClient& c, PcInfo& pc) {
    {
      std::lock_guard<std::mutex> l(sh.mu);
      pc = sh.pc;
    }
    if (pc.lib && c.open(pc.ip, pc.lib)) return true;
    if (!pc_find(pc, 3000, [this] { return stopping(); }) || !pc.lib || !c.open(pc.ip, pc.lib)) return false;
    pc_publish(sh, pc, nullptr);
    return true;
  }
  static std::string safe_installdir(const Kv& state) {
    const std::string d = state.str("installdir");
    return d.find_first_of("/\\:\"") == std::string::npos && d != "." && d != ".." ? d : std::string();
  }
  std::string pc_write_acf(uint32_t appid, Kv& state, bool remote) {
    Kv info;
    char exe[512] = {}, args[1024] = {}, workdir[512] = {};
    if (!lib_app_info(*s, appid, info) || !sc_app_launch_info(s, appid, exe, sizeof exe, args, sizeof args, workdir, sizeof workdir))
      return trf("pc.failed", {sc_error(s)});
    std::string languages, depots, dlc;
    if (const Kv* sl = info.find("common/supported_languages"))
      for (const Kv& k : sl->kids) languages += (languages.empty() ? "" : ",") + k.name;
    if (const Kv* id = state.get("InstalledDepots"))
      for (const Kv& d : id->kids) {
        depots += (depots.empty() ? "" : ",") + d.name;
        const std::string a = d.str("dlcappid");
        if (!a.empty()) dlc += (dlc.empty() ? "" : ",") + a;
      }
    kv_child(state, "sg_exe").value = exe;
    kv_child(state, "sg_args").value = args;
    kv_child(state, "sg_workdir").value = workdir;
    kv_child(state, "sg_depots").value = depots;
    kv_child(state, "sg_dlc").value = dlc;
    if (!languages.empty()) kv_child(state, "sg_languages").value = languages;
    if (remote) kv_child(state, "sg_remote").value = "1";
    std::string owned;   // the game's steamclient answers BIsSubscribedApp from it
    for (uint32_t a : s->owned_apps) owned += (owned.empty() ? "" : ",") + std::to_string(a);
    if (!owned.empty() && !write_whole(app_dir(appid) + "/steamgrator_owned.txt", owned))
      return trf("launch.cannot_write", {app_dir(appid)});
    std::string text;
    kv_write_text(state, text);
    return write_whole(app_acf(appid), text) ? "" : trf("launch.cannot_write", {app_acf(appid)});
  }
  static bool write_whole(const std::string& path, const std::string& text) {
    const std::string tmp = path + ".new";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return false;
    bool ok = std::fwrite(text.data(), 1, text.size(), f) == text.size();
    ok = std::fclose(f) == 0 && ok;
    if (ok) std::remove(path.c_str());   // FAT/exFAT rename doesn't replace
    if (ok && std::rename(tmp.c_str(), path.c_str()) == 0) return true;
    std::remove(tmp.c_str());
    return false;
  }
  std::string pc_state(PcClient& c, uint32_t appid, Kv& state) {
    std::string text, err;
    if (!c.ask("ACF " + std::to_string(appid), text, err)) return pc_reason(err);
    Kv root;
    if (!kv_parse_text(text.data(), text.size(), root) || root.kids.empty() || !root.kids[0].is_obj ||
        safe_installdir(root.kids[0]).empty())
      return trf("pc.failed", {"appmanifest"});
    state = root.kids[0];
    return "";
  }

  // Runs at every start, the game may have been updated on the PC. Returns "" or the error.
  std::string pc_prepare(uint32_t appid) {
    if (installed(appid) && !remote_entry(appid)) return "";
    PcClient c;
    PcInfo pc;
    Kv state;
    std::vector<PcFile> files;
    std::string err;
    if (!pc_open(c, pc)) return tr("pc.not_found");
    if (!(err = pc_state(c, appid, state)).empty()) return err;
    if (!c.tree(appid, files, err)) return pc_reason(err);
    const std::string dir = app_dir(appid), game = dir + "/common/" + safe_installdir(state);
    struct stat st;
    if (!installed(appid) && stat((dir + "/common").c_str(), &st) == 0) return tr("pc.leftovers");
    char build[32] = {};
    sc_acf_get(dir.c_str(), appid, "buildid", build, sizeof build);
    if (!s || s->dead || offline) {
      if (!installed(appid) || state.str("buildid") != build) return tr("pc.needs_steam");
    } else {
      if (!sc_owns_app(s, appid)) return trf("pc.failed", {"license"});
      mkdir(SG_LIBRARY_DIR, 0777);
      mkdir(dir.c_str(), 0777);
      if (!(err = pc_write_acf(appid, state, true)).empty()) return err;
    }
    mkdir((dir + "/common").c_str(), 0777);
    mkdir(game.c_str(), 0777);
    char exe[512] = {};
    sc_acf_get(dir.c_str(), appid, "sg_exe", exe, sizeof exe);
    for (char* p = exe; *p; p++)
      if (*p == '\\') *p = '/';
    const std::string want = lower(exe);
    auto has = [&](const std::string& path) {
      return std::any_of(files.begin(), files.end(), [&](const PcFile& f) { return !f.dir && lower(f.path) == path; });
    };
    {
      std::lock_guard<std::mutex> l(sh.mu);
      if (!sh.pc_play_exe.empty() && has(lower(sh.pc_play_exe))) return "";
      sh.pc_play_exe.clear();
    }
    if (!has(want))
      return trf("launch.exe_not_found", {exe});
    sg_log(sh, "pc: game %u ready to play from %s (%zu files)", appid, pc.name.c_str(), files.size());
    return "";
  }
  void pc_play_step() {
    uint32_t appid;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      if (sh.pc_play_state != Shared::kPcWaiting) return;
      appid = sh.pc_play;
    }
    const std::string err = pc_prepare(appid);
    if (!err.empty()) sg_log(sh, "pc: play %u: %s", appid, err.c_str());
    std::lock_guard<std::mutex> l(sh.mu);
    if (sh.pc_play_state != Shared::kPcWaiting) return;
    for (AppEntry& e : sh.apps)
      if (e.appid == appid) fill_installed(e);
    sh.apps_gen++;
    sh.pc_play_state = err.empty() ? Shared::kPcReady : Shared::kPcFailed;
    if (!err.empty()) {
      sh.message = err;
      sh.message_error = true;
    }
    sh.gen++;
  }

  // Its files were on the PC, so it no longer counts as installed.
  void forget_remote(uint32_t appid) {
    if (!remote_entry(appid)) return;
    std::remove(app_acf(appid).c_str());
    std::remove((app_dir(appid) + "/pc_deleted.txt").c_str());
    std::remove((app_dir(appid) + "/pc_copy.txt").c_str());
  }

  // Runs before install(), which then downloads only what is missing.
  std::string pc_copy_files(uint32_t appid) {
    PcClient c;
    PcInfo pc;
    Kv state;
    std::vector<PcFile> files;
    std::string err;
    if (!pc_open(c, pc)) return tr("pc.not_found");
    if (!(err = pc_state(c, appid, state)).empty()) return err;
    if (!c.tree(appid, files, err)) return pc_reason(err);
    c.close();
    const std::string dir = app_dir(appid), game = dir + "/common/" + safe_installdir(state), journal = dir + "/pc_copy.txt";
    const uint64_t left = pc_copy_left(files, game, journal);
    refresh_sd(true);
    if (sh.sd_total && left + (64u << 20) > sh.sd_free) {
      auto gb = [](uint64_t v) { return std::to_string((v + (1u << 30) - 1) >> 30) + " GB"; };
      return trf("pc.no_space", {gb(left + (64u << 20)), gb(sh.sd_free)});
    }
    forget_remote(appid);
    mkdir((dir + "/common").c_str(), 0777);
    sg_log(sh, "pc: copying %u from %s: %zu items, %llu MB left", appid, pc.name.c_str(), files.size(), (unsigned long long)(left >> 20));
    const uint64_t t0 = mono_ms();
    err = pc_copy(pc.ip, pc.lib, appid, files, game, journal, [this](uint64_t done, uint64_t total) {
      sh.done = done;
      sh.total = total;
      heartbeat();
      return !sh.cancel && !stopping();
    });
    const uint64_t ms = std::max<uint64_t>(1, mono_ms() - t0);
    sg_log(sh, "pc: copy of %u: %s, %llu s, %.1f MB/s", appid, err.empty() ? "complete" : err.c_str(), (unsigned long long)(ms / 1000),
           double(left - std::min(left, pc_copy_left(files, game, journal))) / 1000.0 / double(ms));
    if (!err.empty()) return err == "stopped" ? tr("msg.install_cancelled") : pc_reason(err);
    if (!(err = pc_write_acf(appid, state, false)).empty()) return err;
    std::remove(journal.c_str());
    return "";
  }

  // Runs after sc_app_install, which rewrites the manifest without these. False when it is worth trying again.
  bool install_dlc(uint32_t appid, std::string lang, Progress& p) {
    Kv info, root;
    std::string text;
    if (FILE* f = std::fopen(app_acf(appid).c_str(), "rb")) {
      char buf[4096];
      for (size_t n; (n = std::fread(buf, 1, sizeof buf, f)) > 0;) text.append(buf, n);
      std::fclose(f);
    }
    if (!kv_parse_text(text.data(), text.size(), root) || root.kids.empty() || safe_installdir(root.kids[0]).empty()) {
      s->err = "cannot read " + app_acf(appid);
      return false;
    }
    Kv& state = root.kids[0];
    const std::string dir = app_dir(appid) + "/common/" + safe_installdir(state);
    if (!lib_app_info(*s, appid, info)) return !s->dead;
    if (!info.find("common/supported_languages/" + lang)) lang = "english";   // as the core does
    std::vector<DlcDepot> todo = dlc_left_out(appid, info, state, s->owned_apps, lang);
    for (uint32_t dlc : dlc_candidates(info, s->owned_apps, state.str("UserConfig/DisabledDLC"))) {
      Kv dlc_info;
      if (!lib_app_info(*s, dlc, dlc_info)) {
        if (s->dead) return false;
        sg_log(sh, "dlc %u of %u: no app info (%s); skipped", dlc, appid, sc_error(s));
        continue;
      }
      for (const DlcDepot& d : dlc_depots(info, dlc, dlc_info, lang)) todo.push_back(d);
    }
    for (const DlcDepot& d : todo) {
      sg_log(sh, "dlc %u of %u: depot %u of app %u, %llu MB", d.dlc, appid, d.depot, d.app, (unsigned long long)(d.size >> 20));
      if (!sc_depot_download(s, d.app, d.depot, d.manifest, dir.c_str(), on_progress, &p)) {
        const std::string err = sc_error(s);
        const bool refused = err.find("denied") != std::string::npos || err.find("GetManifestRequestCode eresult") != std::string::npos;
        if (s->dead || !refused) return false;
        sg_log(sh, "dlc %u of %u: %s; skipped", d.dlc, appid, err.c_str());   // must not keep the game from installing
        continue;
      }
      dlc_record(state, d);
      text.clear();
      kv_write_text(state, text);
      if (!write_whole(app_acf(appid), text)) {
        s->err = "cannot write " + app_acf(appid);
        return false;
      }
    }
    return true;
  }

  void install(uint32_t appid) {
    std::string name = "app " + std::to_string(appid);
    {
      std::lock_guard<std::mutex> l(sh.mu);
      for (const AppEntry& e : sh.apps)
        if (e.appid == appid) name = e.name;
      sh.install_appid = appid;
      sh.install_name = name;
      sh.message.clear();
      sh.phase = Phase::Installing;
      sh.gen++;
    }
    sh.done = 0;
    sh.total = 0;
    sh.cancel = false;
    std::string dir = std::string(SG_LIBRARY_DIR) + "/" + std::to_string(appid);
    mkdir(SG_DIR, 0777);
    mkdir(SG_LIBRARY_DIR, 0777);
    mkdir(dir.c_str(), 0777);
    bool copy = false;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      copy = std::find(sh.pc_copy.begin(), sh.pc_copy.end(), appid) != sh.pc_copy.end();
      erase_id(sh.pc_copy, appid);
      struct stat st;
      copy = copy || (sh.pc_games.count(appid) && !installed(appid) && stat((dir + "/pc_copy.txt").c_str(), &st) == 0);
    }
    std::string copy_err;
    if (copy) copy_err = pc_copy_files(appid);
    else {
      forget_remote(appid);
      if (!installed(appid)) std::remove((dir + "/pc_copy.txt").c_str());
    }
    sg_log(sh, "installing %s (%u) in %s", name.c_str(), appid, dir.c_str());
    Progress p{&sh, s};
    // The core falls back to English.
    std::string lang = i18n_game_forced(appid);
    if (lang.empty()) lang = i18n_active().steam;
    sg_log(sh, "installing %u: language %s", appid, lang.c_str());
    bool ok = copy_err.empty() && sc_app_install(s, appid, dir.c_str(), nullptr, lang.c_str(), on_progress, &p) != 0 &&
              install_dlc(appid, lang, p);
    {
      std::lock_guard<std::mutex> l(sh.mu);
      erase_id(sh.interrupted, appid);
      if (!ok) sh.interrupted.push_back(appid);   // kept to resume later
      sh.queue_gen++;
    }
    std::string msg;
    if (ok) msg = trf("msg.installed", {name, dir});
    else if (sh.cancel) msg = tr("msg.install_cancelled");
    else if (!copy_err.empty()) msg = copy_err;
    else msg = trf("msg.install_failed", {name, sc_error(s)});
    sg_log(sh, "install of %u: %s", appid, ok ? "done" : sh.cancel ? "cancelled" : !copy_err.empty() ? copy_err.c_str() : sc_error(s));
    refresh_sd(true);
    std::lock_guard<std::mutex> l(sh.mu);
    for (AppEntry& e : sh.apps)
      if (e.appid == appid) fill_installed(e);
    sh.apps_gen++;
    sh.message = msg;
    sh.message_error = !ok && !sh.cancel;
    sh.phase = Phase::Library;
    sh.install_appid = 0;
    sh.gen++;
  }

  int saved_queue_gen = -1;

  static void erase_id(std::vector<uint32_t>& v, uint32_t id) { v.erase(std::remove(v.begin(), v.end(), id), v.end()); }

  // Worker thread only.
  void save_downloads() {
    std::vector<uint32_t> ids;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      if (sh.queue_gen == saved_queue_gen) return;
      saved_queue_gen = sh.queue_gen;
      ids = sh.queue;
      if (sh.phase == Phase::Installing && sh.install_appid) ids.insert(ids.begin(), sh.install_appid);
      for (uint32_t a : sh.interrupted)
        if (std::find(ids.begin(), ids.end(), a) == ids.end()) ids.push_back(a);
    }
    std::string tmp = SG_DOWNLOADS_FILE ".new";
    FILE* f = std::fopen(tmp.c_str(), "wb");
    if (!f) return;
    for (uint32_t a : ids) std::fprintf(f, "%u\n", a);
    bool ok = std::fclose(f) == 0;
    std::remove(SG_DOWNLOADS_FILE);   // FAT/exFAT rename doesn't replace
    if (ok) std::rename(tmp.c_str(), SG_DOWNLOADS_FILE);
  }

  // Folders without an appmanifest are installs from before this list existed.
  void load_downloads() {
    std::vector<uint32_t> found;
    if (FILE* f = std::fopen(SG_DOWNLOADS_FILE, "rb")) {
      char line[32];
      while (std::fgets(line, sizeof line, f))
        if (uint32_t a = uint32_t(std::strtoul(line, nullptr, 10))) found.push_back(a);
      std::fclose(f);
    }
    if (DIR* d = opendir(SG_LIBRARY_DIR)) {
      while (struct dirent* e = readdir(d)) {
        char* end = nullptr;
        uint32_t a = uint32_t(std::strtoul(e->d_name, &end, 10));
        if (!a || !end || *end) continue;
        std::string common = std::string(SG_LIBRARY_DIR) + "/" + e->d_name + "/common";
        struct stat st;
        if (stat(common.c_str(), &st) == 0 && S_ISDIR(st.st_mode) && !installed(a)) found.push_back(a);
      }
      closedir(d);
    }
    size_t n;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      for (uint32_t a : found)
        if (std::find(sh.interrupted.begin(), sh.interrupted.end(), a) == sh.interrupted.end()) sh.interrupted.push_back(a);
      sh.queue_gen++;
      sh.gen++;
      n = sh.interrupted.size();
    }
    sg_log(sh, "downloads: %zu interrupted", n);   // sg_log takes sh.mu itself
  }

  // The appmanifest goes first, so the game stops being installed even if a file can't be removed.
  // steamgrator/ stays, it has the cloud saves.
  void uninstall(uint32_t appid) {
    std::string name = "app " + std::to_string(appid);
    {
      std::lock_guard<std::mutex> l(sh.mu);
      for (const AppEntry& e : sh.apps)
        if (e.appid == appid) name = e.name;
      sh.message = trf("msg.deleting", {name});
      sh.message_error = false;
      sh.gen++;
    }
    sh.deleting = appid;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      erase_id(sh.interrupted, appid);
      erase_id(sh.queue, appid);
      sh.queue_gen++;
    }
    std::string dir = std::string(SG_LIBRARY_DIR) + "/" + std::to_string(appid);
    sg_log(sh, "deleting %s (%u) in %s", name.c_str(), appid, dir.c_str());
    char acf[160];
    std::snprintf(acf, sizeof acf, "%s/appmanifest_%u.acf", dir.c_str(), appid);
    bool ok = unlink(acf) == 0 || errno == ENOENT;
    uint64_t files = 0;
    if (DIR* d = opendir(dir.c_str())) {
      while (struct dirent* e = readdir(d)) {
        if (!std::strcmp(e->d_name, ".") || !std::strcmp(e->d_name, "..") || !std::strcmp(e->d_name, "steamgrator")) continue;
        std::string p = dir + "/" + e->d_name;
        struct stat st;
        if (stat(p.c_str(), &st) == 0 && S_ISDIR(st.st_mode)) ok = remove_tree(p, files, sh) && ok;
        else if (unlink(p.c_str()) == 0) files++;
        else ok = false;
      }
      closedir(d);
    }
    rmdir(dir.c_str());   // fails if there are cloud saves, on purpose
    std::string msg = ok ? trf("msg.deleted", {name, std::to_string(files)})
                         : trf("msg.delete_partial", {name, std::to_string(files)});
    sg_log(sh, "delete of %u: %s, %s files", appid, ok ? "done" : "not everything could be deleted", std::to_string(files).c_str());
    sh.deleting = 0;
    refresh_sd(true);
    std::lock_guard<std::mutex> l(sh.mu);
    for (AppEntry& e : sh.apps)
      if (e.appid == appid) fill_installed(e);
    sh.apps_gen++;
    sh.message = msg;
    sh.message_error = !ok;
    sh.gen++;
  }

  uint64_t last_sd = 0;
  void refresh_sd(bool now = false) {
    uint64_t t = mono_ms();
    if (!now && last_sd && t - last_sd < 15000) return;
    last_sd = t;
    struct statvfs v;
    if (statvfs("sdmc:/", &v) != 0) return;
    uint64_t unit = v.f_frsize ? v.f_frsize : v.f_bsize;
    sh.sd_free = uint64_t(v.f_bavail) * unit;
    sh.sd_total = uint64_t(v.f_blocks) * unit;
    std::lock_guard<std::mutex> l(sh.mu);
    sh.gen++;
  }

  SaveSync saves{sh};
  void heartbeat() {
    const uint64_t now = mono_ms();
    const int every = s->heartbeat_s > 0 && s->heartbeat_s < 15 ? s->heartbeat_s : 9;
    if (last_hb && now - last_hb < uint64_t(every) * 1000) return;
    last_hb = now;
    if (!s->dead && !cm_send(*s, 703, pb::Writer())) s->dead = true;   // CMsgClientHeartBeat
  }

  uint64_t last_hb = 0;
  void idle(int wait_ms = 100) {
    persona_ask();
    CmMsg m;
    for (int n = 0; n < 64 && !stopping() && cm_recv(*s, m, wait_ms); n++) {
      if (m.emsg == 766) on_persona_state(m);   // CMsgClientPersonaState
    }
    heartbeat();
  }

  // Works only for accounts that logged on online here before. until_proxy returns false once the PC shows up.
  bool run_offline(bool fallback = false, bool until_proxy = false) {
    const int proxy_gen = g_proxy_gen;
    refresh_sd(true);
    publish_accounts(sh);
    load_token(account, token);
    unsigned long long steamid = token.empty() ? 0 : sc_token_steamid(token.c_str());
    int n = account.empty() ? -1 : sc_offline_apps(account.c_str(), nullptr, 0);
    if (!steamid || n < 0 || sc_offline_steamid(account.c_str()) != steamid) {
      sg_log(sh, "offline mode: %s never signed in online on this console", account.empty() ? "(not signed in)" : account.c_str());
      if (fallback) return false;
      set_message(sh, trf("msg.offline_never", {SG_OFFLINE_FILE}));
      sh.set_phase(Phase::Error);
      while (nap(1000)) {
      }
      return true;
    }
    offline = true;
    persona_start(steamid);
    std::vector<uint32_t> ids(size_t(n > 0 ? n : 0));
    if (n > 0) sc_offline_apps(account.c_str(), ids.data(), n);
    std::map<uint32_t, std::pair<std::string, std::string>> names;
    if (FILE* f = std::fopen(SG_DIR "/cache/library.txt", "rb")) {
      char line[1024];
      while (std::fgets(line, sizeof line, f)) {
        char* t1 = std::strchr(line, '\t');
        char* t2 = t1 ? std::strchr(t1 + 1, '\t') : nullptr;
        if (!t2) continue;
        *t1 = *t2 = 0;
        t2[1 + std::strcspn(t2 + 1, "\r\n")] = 0;
        names[uint32_t(std::strtoul(line, nullptr, 10))] = {t1 + 1, t2 + 1};
      }
      std::fclose(f);
    }
    std::vector<AppEntry> apps;
    for (uint32_t id : ids) {
      AppEntry e;
      e.appid = id;
      fill_installed(e);
      auto it = names.find(id);
      if (it != names.end()) { e.type = lower(it->second.first); e.name = it->second.second; }
      bool listed = e.type == "game" || e.type == "application" || e.type == "tool" || e.type == "demo" || e.type == "beta";
      if (!listed && !(e.type.empty() && e.installed)) continue;
      if (e.name.empty()) e.name = "app " + std::to_string(id);
      apps.push_back(e);
    }
    std::sort(apps.begin(), apps.end(), [](const AppEntry& a, const AppEntry& b) { return lower(a.name) < lower(b.name); });
    std::stable_partition(apps.begin(), apps.end(), [](const AppEntry& a) { return a.appid == 480; });
    char when[32] = "?";
    if (uint32_t v = sc_offline_validated(account.c_str())) {
      time_t t = time_t(v);
      std::strftime(when, sizeof when, tr("fmt.date"), std::localtime(&t));
    }
    sg_log(sh, "offline mode: %s, %zu apps from the licenses saved on %s", account.c_str(), apps.size(), when);
    {
      std::lock_guard<std::mutex> l(sh.mu);
      sh.account = account;
      sh.apps.swap(apps);
      sh.apps_gen++;
      sh.offline = true;
      sh.message = trf(fallback ? "msg.offline_fallback" : "msg.offline_chosen", {when});
      sh.message_error = fallback;
      sh.phase = Phase::Library;
      sh.gen++;
    }
    load_downloads();
    while (!stopping()) {
      if (until_proxy && proxy_gen != g_proxy_gen) {
        std::lock_guard<std::mutex> l(sh.mu);
        if (sh.pc_play_state == Shared::kPcIdle && !sh.req_uninstall) {
          sh.offline = offline = false;
          sh.message.clear();
          sh.gen++;
          return false;
        }
      }
      uint32_t drop = 0;
      bool held = false;
      {
        std::lock_guard<std::mutex> l(sh.mu);
        drop = sh.req_uninstall;
        sh.req_uninstall = 0;
        for (uint32_t a : sh.queue)
          if (std::find(sh.interrupted.begin(), sh.interrupted.end(), a) == sh.interrupted.end()) sh.interrupted.push_back(a);
        if (!sh.queue.empty()) {
          sh.queue.clear();
          sh.queue_gen++;
          sh.message = tr(fallback ? "msg.install_needs_steam_fallback" : "msg.install_needs_steam_offline");
          sh.message_error = true;
          sh.gen++;
          held = true;
        }
      }
      if (held) sg_log(sh, "offline mode: the download stays interrupted");
      if (drop) uninstall(drop);
      pc_play_step();
      save_downloads();
      refresh_sd();
      nap(100);
    }
    sg_log(sh, "worker ended");
    return true;
  }

  bool take_offline_request() {
    std::lock_guard<std::mutex> l(sh.mu);
    bool r = sh.req_offline;
    sh.req_offline = false;
    return r;
  }

  bool go_offline() {
    sg_log(sh, "offline mode chosen without a connection");
    if (run_offline(true)) return true;
    set_message(sh, tr("msg.offline_unavailable"));
    sh.set_phase(Phase::Error);
    return false;
  }

  void run() {
    if (sg_offline_mode()) {
      run_offline();
      return;
    }
    refresh_sd(true);
    publish_accounts(sh);
    load_token(account, token);
    bool logged = false, have_library = false;
    uint64_t logon_ms = 0;
    while (!stopping()) {
      if (!logged || !have_library) {
        const int proxy_gen = g_proxy_gen;
        int r = logged ? kOk : establish();
        if (r == kQuit) break;
        if (r == kOk) {
          logged = true;
          last_hb = 0;
          persona_start(sc_steamid(s));
          take_offline_request();   // Y was pressed but it connected anyway
          if (have_library) sh.set_phase(Phase::Library);
          else if (fetch_library()) {
            if (!have_library) load_downloads();
            have_library = true;
            fetch_collections();
          }
          else r = kFail;
          logon_ms = mono_ms();
        }
        if (r == kFail && take_offline_request()) {
          if (go_offline()) return;
          continue;
        }
        if (r == kFail && net_down && proxy_gen != g_proxy_gen) continue;
        if (r == kFail && !have_library && net_down) {
          sg_log(sh, "no connection at the start: trying offline mode");
          if (run_offline(true, true)) return;
          if (proxy_gen != g_proxy_gen) continue;
          sg_log(sh, "offline mode unavailable; still trying online");
        }
        if (r == kFail) {
          logged = false;
          sh.set_phase(Phase::Error);
          {
            std::lock_guard<std::mutex> l(sh.mu);
            sh.req_retry = false;
          }
          if (!nap(30000, &sh.req_retry)) break;
          if (take_offline_request()) {
            if (go_offline()) return;
            continue;
          }
          std::lock_guard<std::mutex> l(sh.mu);
          sh.req_retry = false;
          sh.message.clear();
        }
        continue;
      }
      uint32_t want = 0, drop = 0;
      {
        std::lock_guard<std::mutex> l(sh.mu);
        drop = sh.req_uninstall;
        sh.req_uninstall = 0;
        if (!drop && !sh.queue.empty()) {   // the queue waits for the next pass
          want = sh.queue.front();
          sh.queue.erase(sh.queue.begin());
          sh.install_appid = want;
          sh.phase = Phase::Installing;
          sh.gen++;
          sh.queue_gen++;
        }
      }
      if (drop) {
        uninstall(drop);
        save_downloads();
      } else if (want) {
        save_downloads();   // before the download, so a crash leaves it as interrupted
        install(want);
        save_downloads();
      } else {
        pc_play_step();
        save_downloads();
        refresh_sd();
        ach_worker_step(sh, *s);
        bool pc_first;   // the saves need the appmanifest pc_play_step writes
        {
          std::lock_guard<std::mutex> l(sh.mu);
          pc_first = sh.pc_play_state == Shared::kPcWaiting;
        }
        if (!pc_first) saves.step(*s, sc_steamid(s), [this] { heartbeat(); });
        idle(100);
      }
      if (s->dead) {
        sg_log(sh, "connection to Steam lost; reconnecting");
        logged = false;
        // Don't hammer Steam when sessions keep dropping. A cancelled install drops it on purpose.
        bool cancelled = sh.cancel.exchange(false);
        if (!cancelled && mono_ms() - logon_ms < 60000 && !nap(10000)) break;
      }
    }
    sg_log(sh, "worker ended");
  }
};
// One kept connection per thread, 40 covers went from 4.6 s to 0.8 s compared to one connection each.
// 5 threads because the console only has 8 BSD sessions. Only one runs during an install, which needs the sockets.
constexpr int kCoverThreads = 5;
constexpr uint64_t kCoverIdleMs = 8000;
constexpr const char* kCdnHost = "cdn.cloudflare.steamstatic.com";
std::atomic<int> g_cover_failures_logged{0};
uint64_t now_ms() { return armTicksToNs(armGetSystemTick()) / 1000000; }
constexpr int kCoverDetail = 10, kCoverBatch = 24;
std::atomic<int> g_cover_detail{0}, g_cover_batch_n{0}, g_cover_batches_logged{0};
std::atomic<uint64_t> g_cover_batch_t0{0}, g_sum_connect{0}, g_sum_tls{0}, g_sum_http{0}, g_sum_decode{0}, g_sum_new{0};
void cover_timing(Shared& sh, uint32_t appid, const char* tag, const CdnTiming& t, uint32_t decode_ms, size_t bytes) {
  if (g_cover_detail.fetch_add(1) < kCoverDetail)
    sg_log(sh, "cover %u%s: %s, connect %u ms, tls %u ms, http %u ms (%zu KB), decode %u ms", appid, tag,
           t.reused ? "reused connection" : "new connection", unsigned(t.connect_ms), unsigned(t.tls_ms), unsigned(t.http_ms),
           bytes / 1024, unsigned(decode_ms));
  g_sum_connect += t.connect_ms;
  g_sum_tls += t.tls_ms;
  g_sum_http += t.http_ms;
  g_sum_decode += decode_ms;
  g_sum_new += t.reused ? 0 : 1;
  if (g_cover_batch_n.fetch_add(1) + 1 != kCoverBatch) return;
  const uint64_t t0 = g_cover_batch_t0.exchange(0), c = g_sum_connect.exchange(0), l = g_sum_tls.exchange(0),
                 h = g_sum_http.exchange(0), d = g_sum_decode.exchange(0), n = g_sum_new.exchange(0);
  g_cover_batch_n = 0;
  if (g_cover_batches_logged.fetch_add(1) < 6)
    sg_log(sh, "covers: %d from the network in %llu ms (%d threads), %llu new connections; average per cover: connect %llu, tls %llu, "
           "http %llu, decode %llu ms", kCoverBatch, (unsigned long long)(now_ms() - t0), kCoverThreads,
           (unsigned long long)n, (unsigned long long)(c / kCoverBatch), (unsigned long long)(l / kCoverBatch),
           (unsigned long long)(h / kCoverBatch), (unsigned long long)(d / kCoverBatch));
}

void cover_dirs() {
  mkdir(SG_DIR, 0777);
  mkdir(SG_DIR "/cache", 0777);
  mkdir(SG_COVER_DIR, 0777);
}

// No kept connection here, few games need it.
constexpr const char* kAssetHost = "shared.akamai.steamstatic.com";
bool art_lookup(uint32_t appid, StoreArt& art, std::string& err) {
  HttpRequest rq;
  rq.host = "api.steampowered.com";
  rq.path = "/IStoreBrowseService/GetItems/v1/?input_json=%7B%22ids%22%3A%5B%7B%22appid%22%3A" + std::to_string(appid) +
            "%7D%5D%2C%22context%22%3A%7B%22language%22%3A%22english%22%2C%22country_code%22%3A%22US%22%7D%2C"
            "%22data_request%22%3A%7B%22include_assets%22%3Atrue%7D%7D";
  std::vector<uint8_t> body;
  const int status = http_request(rq, body, err, 20000);
  if (status != 200) {
    if (status >= 0) err = "HTTP " + std::to_string(status);
    return false;
  }
  if (store_art_parse(appid, std::string(body.begin(), body.end()), art)) return true;
  err = "invalid response";
  return false;
}

// Older versions wrote .none after trying only the fixed addresses, so it doesn't count.
template <class Decode>
CoverState fetch_art(Shared& sh, KeepAlive& cdn, bool offline, uint32_t appid, const char* tag,
                     std::initializer_list<const char*> arts, Decode decode) {
  char path[112], none[112];
  std::snprintf(path, sizeof path, SG_COVER_DIR "/%u%s.jpg", appid, tag);
  std::snprintf(none, sizeof none, SG_COVER_DIR "/%u%s.none2", appid, tag);
  struct stat st;
  if (stat(none, &st) == 0) return CoverState::Missing;
  uint8_t* data = nullptr;
  size_t size = 0;
  if (read_file_bounded(path, kMaxImageFile, &data, &size)) {
    bool ok = decode(data, size);
    std::free(data);
    if (ok) return CoverState::Ok;
    std::remove(path);   // damaged, probably an interrupted write
  }
  if (offline) return CoverState::Missing;   // not cached, so it's fetched once online
  uint64_t zero = 0;
  g_cover_batch_t0.compare_exchange_strong(zero, now_ms());
  CdnTiming all;
  std::vector<std::string> paths;
  for (const char* art : arts) paths.push_back("/steam/apps/" + std::to_string(appid) + "/" + art);
  bool looked_up = false;
again:
  for (const std::string& art : paths) {
    std::vector<uint8_t> body;
    std::string err;
    CdnTiming t;
    int status;
    if (looked_up) {
      HttpRequest rq;
      rq.host = kAssetHost;
      rq.path = art;
      const uint64_t h0 = now_ms();
      status = http_request(rq, body, err, 20000);
      t.http_ms = uint32_t(now_ms() - h0);
      if (status == 200 && body.size() > kMaxImageFile) continue;
    } else {
      status = cdn.get(art, body, err, kMaxImageFile, 20000, &t);
    }
    all.connect_ms += t.connect_ms;
    all.tls_ms += t.tls_ms;
    all.http_ms += t.http_ms;
    all.reused = all.reused || t.reused;
    if (sh.quit) return CoverState::Failed;
    if (status == 404 || status == 403) continue;
    if (status != 200) {
      if (g_cover_failures_logged++ < 20)
        sg_log(sh, "cover %u%s: %s", appid, tag, status < 0 ? err.c_str() : ("HTTP " + std::to_string(status)).c_str());
      return CoverState::Failed;
    }
    const uint64_t d0 = now_ms();
    const bool decoded = decode(body.data(), body.size());
    cover_timing(sh, appid, tag, all, uint32_t(now_ms() - d0), body.size());
    if (!decoded) continue;
    cover_dirs();
    std::string tmp = std::string(path) + ".new";
    if (FILE* f = std::fopen(tmp.c_str(), "wb")) {
      bool ok = std::fwrite(body.data(), 1, body.size(), f) == body.size();
      ok = std::fclose(f) == 0 && ok;
      if (!ok || std::rename(tmp.c_str(), path) != 0) std::remove(tmp.c_str());
    }
    return CoverState::Ok;
  }
  if (!looked_up) {
    looked_up = true;
    StoreArt found;
    std::string err;
    if (!art_lookup(appid, found, err)) {
      if (sh.quit) return CoverState::Failed;
      if (g_cover_failures_logged++ < 20) sg_log(sh, "cover %u%s: store lookup: %s", appid, tag, err.c_str());
      return CoverState::Failed;
    }
    paths.clear();
    if (*tag) {
      if (!found.hero.empty()) paths.push_back(found.hero);
    } else {
      if (!found.capsule.empty()) paths.push_back(found.capsule);
      if (!found.header.empty()) paths.push_back(found.header);
    }
    if (!paths.empty()) goto again;
  }
  cover_dirs();
  if (FILE* f = std::fopen(none, "wb")) std::fclose(f);
  std::snprintf(none, sizeof none, SG_COVER_DIR "/%u%s.none", appid, tag);
  std::remove(none);
  return CoverState::Missing;
}

struct CoverThread {
  Shared* sh;
  int index;
};

void cover_thread(void* arg) {
  CoverThread& ct = *static_cast<CoverThread*>(arg);
  Shared& sh = *ct.sh;
  KeepAlive cdn(kCdnHost), assets(kAssetHost);   // assets: achievement icons
  uint64_t last_used = 0;
  while (!sh.quit) {
    uint32_t appid = 0;
    bool hero = false, offline = sh.offline_chosen;
    {
      std::lock_guard<std::mutex> l(sh.mu);
      offline = offline || sh.offline;
      if (ct.index == 0 || sh.phase != Phase::Installing) {
        if (sh.hero_want && sh.hero_taken != sh.hero_want) {
          appid = sh.hero_taken = sh.hero_want;
          hero = true;
        }
        for (size_t i = 0; !appid && i < sh.cover_want.size() && sh.covers_ready.size() < 8; i++) {
          uint32_t a = sh.cover_want[i];
          bool taken = std::find(sh.cover_busy.begin(), sh.cover_busy.end(), a) != sh.cover_busy.end();
          for (const CoverResult& r : sh.covers_ready) taken |= r.appid == a;
          if (taken) continue;
          appid = a;
          sh.cover_want.erase(sh.cover_want.begin() + long(i));
          sh.cover_busy.push_back(a);
        }
      }
    }
    if (!appid && ach_cover_step(sh, assets, cdn, ct.index == 0)) {
      last_used = now_ms();
      continue;
    }
    if (!appid) {
      if (now_ms() - last_used > kCoverIdleMs) {
        if (cdn.is_open()) cdn.close();
        if (assets.is_open()) assets.close();
      }
      sleep_or_quit(sh, 50);
      continue;
    }
    last_used = now_ms();
    if (hero) {
      Pixels px;
      CoverState st = fetch_art(sh, cdn, offline, appid, "_hero", {"library_hero.jpg"},
                                [&](const uint8_t* d, size_t n) { return hero_decode(d, n, px); });
      std::lock_guard<std::mutex> l(sh.mu);
      sh.hero_ready = static_cast<Pixels&&>(px);
      sh.hero_ready_appid = appid;
      sh.hero_ready_state = st;
      sh.gen++;
      continue;
    }
    CoverResult r;
    r.appid = appid;
    r.state = fetch_art(sh, cdn, offline, appid, "", {"library_600x900.jpg", "header.jpg"},
                        [&](const uint8_t* d, size_t n) { return cover_decode(d, n, r.grid, r.big); });
    std::lock_guard<std::mutex> l(sh.mu);
    sh.cover_busy.erase(std::remove(sh.cover_busy.begin(), sh.cover_busy.end(), appid), sh.cover_busy.end());
    sh.covers_ready.push_back(static_cast<CoverResult&&>(r));
    sh.gen++;
  }
}
// The store allows about 200 requests per 5 minutes per address, hence the 1.5 s between them.
// Paused during installs, which need the sockets.
std::string store_file(const std::string& lang) {
  return lang == "brazilian" ? std::string(SG_STORE_FILE) : SG_DIR "/cache/store-" + lang + ".txt";
}

void store_thread(void* arg) {
  Shared& sh = *static_cast<Shared*>(arg);
  std::map<uint32_t, bool> have;
  std::map<uint32_t, uint64_t> retry_at;  // ms
  // An entry with appid 0 tells the UI to drop the old language's facts.
  std::string lang;
  // The app may have stopped mid-write.
  bool need_nl = false;
  auto load_cache = [&] {
    have.clear();
    retry_at.clear();
    std::vector<StoreInfo> cached;
    std::string text;
    if (read_text_file(store_file(lang), text, 8u << 20)) {
      const int bad = store_load(text, cached);
      need_nl = !text.empty() && text.back() != '\n';
      if (bad) sg_log(sh, "store: %d bad lines in %s ignored", bad, store_file(lang).c_str());
      for (const StoreInfo& si : cached) have[si.appid] = true;
    } else {
      need_nl = false;
    }
    std::lock_guard<std::mutex> l(sh.mu);
    sh.store_ready.push_back(StoreInfo());
    for (StoreInfo& si : cached) sh.store_ready.push_back(static_cast<StoreInfo&&>(si));
    sh.gen++;
  };
  int failures_logged = 0;
  uint64_t rest_until = 0;
  while (!sh.quit) {
    if (lang != i18n_active().steam) {
      lang = i18n_active().steam;
      load_cache();
    }
    uint32_t appid = 0;
    const uint64_t now = mono_ms();
    {
      std::lock_guard<std::mutex> l(sh.mu);
      const bool can = !sh.offline_chosen && !sh.offline && now >= rest_until && sh.phase != Phase::Installing &&
                       (sh.phase == Phase::Library || sh.phase == Phase::FetchingLibrary || !sh.apps.empty());
      auto wanted = [&](uint32_t a) {
        auto r = retry_at.find(a);
        return a && !have.count(a) && (r == retry_at.end() || now >= r->second);
      };
      if (can) {
        if (wanted(sh.store_first)) appid = sh.store_first;
        for (size_t i = 0; !appid && i < sh.apps.size(); i++)
          if (wanted(sh.apps[i].appid)) appid = sh.apps[i].appid;
      }
    }
    if (!appid) {
      sleep_or_quit(sh, 500);
      continue;
    }
    HttpRequest rq;
    rq.host = "store.steampowered.com";
    rq.path = "/api/appdetails?appids=" + std::to_string(appid) + "&l=" + lang + "&filters=genres,basic";
    std::vector<uint8_t> body;
    std::string err;
    const int status = http_request(rq, body, err, 20000);
    if (sh.quit) break;
    StoreInfo si;
    if (lang != i18n_active().steam) continue;
    if (status == 200 && store_parse(appid, std::string(body.begin(), body.end()), si)) {
      have[appid] = true;
      mkdir(SG_DIR "/cache", 0777);
      if (FILE* f = std::fopen(store_file(lang).c_str(), "ab")) {
        std::fprintf(f, "%s%s\n", need_nl ? "\n" : "", store_to_line(si).c_str());
        need_nl = false;
        std::fclose(f);
      }
      std::lock_guard<std::mutex> l(sh.mu);
      sh.store_ready.push_back(static_cast<StoreInfo&&>(si));
      sh.gen++;
    } else {
      if (failures_logged++ < 10)
        sg_log(sh, "store %u: %s", appid, status < 0 ? err.c_str() : ("HTTP " + std::to_string(status)).c_str());
      if (status == 429 || status == 403) rest_until = mono_ms() + 5 * 60 * 1000;   // rate limited
      else retry_at[appid] = mono_ms() + 10 * 60 * 1000;
    }
    sleep_or_quit(sh, 1500);
  }
}
}  // namespace

void sg_log(Shared& sh, const char* fmt, ...) {
  char line[512];
  va_list ap;
  va_start(ap, fmt);
  std::vsnprintf(line, sizeof line, fmt, ap);
  va_end(ap);
  {
    std::lock_guard<std::mutex> l(g_log_mu);
    if (!g_log) {
      mkdir(SG_DIR, 0777);
      g_log = std::fopen(SG_DIR "/app.log", "w");
    }
    if (g_log) {
      std::fprintf(g_log, "%s\n", line);
      std::fflush(g_log);   // so a crash keeps the log
    }
  }
  std::lock_guard<std::mutex> l(sh.mu);
  sh.log_tail.push_back(line);
  if (sh.log_tail.size() > 12) sh.log_tail.erase(sh.log_tail.begin());
  sh.gen++;
}

bool sg_offline_mode() {
  FILE* f = std::fopen(SG_OFFLINE_FILE, "rb");
  if (!f) return false;
  int c = std::fgetc(f);
  std::fclose(f);
  return c == '1';
}

namespace {
std::atomic<int> g_cloud_sync{-1};   // -1: not read yet
}
bool sg_cloud_sync() {
  int v = g_cloud_sync;
  if (v < 0) {
    v = 1;
    if (FILE* f = std::fopen(SG_CLOUD_FILE, "rb")) {
      v = std::fgetc(f) != '0';
      std::fclose(f);
    }
    g_cloud_sync = v;
  }
  return v != 0;
}
bool sg_set_cloud_sync(bool on) {
  mkdir(SG_DIR, 0777);
  FILE* f = std::fopen(SG_CLOUD_FILE, "wb");
  bool ok = f && std::fputs(on ? "1\n" : "0\n", f) >= 0;
  if (f) ok = std::fclose(f) == 0 && ok;
  if (ok) g_cloud_sync = on;
  return ok;
}

bool sg_set_offline_mode(bool on) {
  mkdir(SG_DIR, 0777);
  FILE* f = std::fopen(SG_OFFLINE_FILE, "wb");
  bool ok = f && std::fputs(on ? "1\n" : "0\n", f) >= 0;
  if (f) ok = std::fclose(f) == 0 && ok;
  return ok;
}

namespace {
void next_session(Shared& sh) {
  int req;
  std::string want, current;
  {
    std::lock_guard<std::mutex> l(sh.mu);
    req = sh.req_session;
    want = sh.req_account;
    current = sh.account;
    sh.req_session = Shared::kSessNone;
    sh.req_account.clear();
  }
  std::string acct, tok;
  switch (req) {
    case Shared::kSessSwitch:
      if (account_name_ok(want) && load_token_file(account_file(want), acct, tok) && write_token_file(SG_TOKEN_FILE, acct, tok)) {
        sg_log(sh, "account: switching from %s to %s", current.empty() ? "(none)" : current.c_str(), acct.c_str());
      } else {
        sg_log(sh, "account: could not switch to %s", want.c_str());
        set_message(sh, trf("msg.account_switch_failed", {want}));
      }
      break;
    case Shared::kSessAdd:
      std::remove(SG_TOKEN_FILE);
      if (sg_offline_mode()) sg_set_offline_mode(false);   // a login needs Steam
      sg_log(sh, "account: adding another one (QR)");
      break;
    case Shared::kSessLogout: {
      load_token(acct, tok);
      if (acct.empty()) acct = current;
      if (account_name_ok(acct)) std::remove(account_file(acct).c_str());
      std::remove(SG_TOKEN_FILE);
      if (sg_offline_mode()) sg_set_offline_mode(false);
      sg_log(sh, "account: %s signed out; token deleted", acct.empty() ? "(none)" : acct.c_str());
      set_message(sh, trf("msg.logged_out", {acct}), false);
      break;
    }
    case Shared::kSessMode:
      sg_log(sh, "mode: %s without restarting the app", sg_offline_mode() ? "offline" : "online");
      break;
    default:
      break;
  }
  {
    std::lock_guard<std::mutex> l(sh.mu);
    sh.phase = Phase::Connecting;
    sh.account.clear();
    sh.persona.clear();
    sh.steamid = 0;
    sh.qr_url.clear();
    sh.offline = false;
    sh.apps.clear();
    sh.apps_gen++;
    for (uint32_t a : sh.queue)
      if (std::find(sh.interrupted.begin(), sh.interrupted.end(), a) == sh.interrupted.end()) sh.interrupted.push_back(a);
    sh.queue.clear();
    sh.queue_gen++;
    sh.install_appid = 0;
    sh.req_uninstall = 0;
    sh.req_new_qr = sh.req_retry = sh.req_offline = false;
    sh.cancel = false;
    sh.store_first = 0;
    sh.cover_want.clear();
    sh.save_conflicts.clear();
    sh.save_answers.clear();
    sh.save_check_state = Shared::kSaveIdle;
    sh.pc_copy.clear();
    sh.pc_play_state = Shared::kPcIdle;
    sh.ach_want = 0;
    sh.ach_ready = AchList();
    sh.ach_icon_want.clear();
    sh.collections.clear();
    sh.collections_gen++;
    sh.avatar_small.reset();
    sh.avatar_big.reset();
    sh.avatar_gen++;
    sh.session_gen++;
    sh.gen++;
  }
}
}  // namespace

void steam_worker(Shared* sh) {
  // No fixed core. On the default one they compete with the UI and the worker.
  static CoverThread args[kCoverThreads];
  Thread th[kCoverThreads];
  bool started[kCoverThreads] = {};
  sh->offline_chosen = sg_offline_mode();
  if (sh->offline_chosen) use_proxy(*sh, PcInfo(), true);
  else pc_setup(*sh, true);
  Thread pc_th;
  const bool pc_started = R_SUCCEEDED(threadCreate(&pc_th, pc_thread, sh, nullptr, 0x20000, 0x3B, -2)) &&
                          R_SUCCEEDED(threadStart(&pc_th));
  if (!pc_started) sg_log(*sh, "PC thread failed");
  u64 cores = 0;
  if (R_FAILED(svcGetInfo(&cores, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0))) cores = 0;
  int spread = 0;
  for (int i = 0; i < kCoverThreads; i++) {
    args[i] = {sh, i};
    started[i] = R_SUCCEEDED(threadCreate(&th[i], cover_thread, &args[i], nullptr, 0x40000, 0x3B, -2));
    if (started[i] && cores && R_SUCCEEDED(svcSetThreadCoreMask(th[i].handle, -1, u32(cores)))) spread++;
    started[i] = started[i] && R_SUCCEEDED(threadStart(&th[i]));
    if (!started[i]) sg_log(*sh, "cover thread %d failed", i);
  }
  sg_log(*sh, "covers: %d threads, %d on any core (mask 0x%llx)", kCoverThreads, spread, (unsigned long long)cores);
  Thread store_th;
  const bool store_started = R_SUCCEEDED(threadCreate(&store_th, store_thread, sh, nullptr, 0x40000, 0x3B, -2)) &&
                             R_SUCCEEDED(threadStart(&store_th));
  if (!store_started) sg_log(*sh, "store thread failed");
  if (sh->hold_login) update_check();   // after pc_setup, which chooses the proxy
  while (sh->hold_login && !sh->quit) svcSleepThread(20000000ll);
  while (!sh->quit) {
    sh->offline_chosen = sg_offline_mode();
    load_collections(*sh);
    {
      Worker w(*sh);
      w.run();
      if (!sh->quit && sh->leave) w.logoff();
    }
    if (sh->quit || !sh->leave) break;
    next_session(*sh);
    sh->leave = false;
  }
  sh->quit = true;
  if (pc_started) {
    threadWaitForExit(&pc_th);
    threadClose(&pc_th);
  }
  if (store_started) {
    threadWaitForExit(&store_th);
    threadClose(&store_th);
  }
  for (int i = 0; i < kCoverThreads; i++)
    if (started[i]) {
      threadWaitForExit(&th[i]);
      threadClose(&th[i]);
    }
}
