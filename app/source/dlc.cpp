#include "dlc.h"
#include <algorithm>
#include <cctype>
#include <cstdlib>

namespace {
std::vector<std::string> split(const std::string& s) {
  std::vector<std::string> out;
  std::string t;
  for (char c : s + ",") {
    if (c == ',') {
      if (!t.empty()) out.push_back(t);
      t.clear();
    } else if (c != ' ') {
      t += char(std::tolower(static_cast<unsigned char>(c)));
    }
  }
  return out;
}
bool has(const std::vector<std::string>& v, const std::string& s) { return std::find(v.begin(), v.end(), s) != v.end(); }
uint32_t id(const std::string& s) {
  return s.empty() || s.size() > 10 || s.find_first_not_of("0123456789") != std::string::npos
             ? 0 : uint32_t(std::strtoull(s.c_str(), nullptr, 10));
}
// Older app info has the manifest id as the value of "public".
uint64_t public_manifest(const Kv& depot) {
  const std::string gid = depot.str("manifests/public/gid", depot.str("manifests/public"));
  return std::strtoull(gid.c_str(), nullptr, 10);
}
// False when the depot is not for this console or has no public version.
bool read_depot(const Kv& d, const std::string& language, DlcDepot& x) {
  x.depot = id(d.name);
  x.manifest = public_manifest(d);
  x.size = std::strtoull(d.str("manifests/public/size").c_str(), nullptr, 10);
  if (!x.depot || !x.manifest || d.find("depotfromapp")) return false;
  const std::vector<std::string> os = split(d.str("config/oslist")), lang = split(d.str("config/language"));
  return (os.empty() || has(os, "windows")) && (lang.empty() || has(lang, language));
}
void add_to_list(Kv& list, const std::string& what) {
  if (!has(split(list.value), what)) list.value += (list.value.empty() ? "" : ",") + what;
}
}  // namespace

std::vector<DlcDepot> dlc_left_out(uint32_t game, const Kv& game_info, const Kv& state, const std::set<uint32_t>& owned,
                                   const std::string& language) {
  std::vector<DlcDepot> out;
  const Kv* depots = game_info.find("depots");
  if (!depots) return out;
  const std::vector<std::string> off = split(state.str("UserConfig/DisabledDLC"));
  for (const Kv& d : depots->kids) {
    DlcDepot x;
    x.app = game;
    x.dlc = id(d.str("dlcappid"));
    if (!x.dlc || !owned.count(x.dlc) || has(off, std::to_string(x.dlc)) || !read_depot(d, language, x)) continue;
    if (!state.find("InstalledDepots/" + d.name)) out.push_back(x);
  }
  return out;
}

std::vector<uint32_t> dlc_candidates(const Kv& game_info, const std::set<uint32_t>& owned, const std::string& disabled) {
  std::vector<uint32_t> out;
  if (game_info.str("depots/hasdepotsindlc") != "1") return out;
  const std::vector<std::string> off = split(disabled);
  for (const std::string& s : split(game_info.str("extended/listofdlc"))) {
    const uint32_t dlc = id(s);
    if (dlc && owned.count(dlc) && !has(off, s) && std::find(out.begin(), out.end(), dlc) == out.end()) out.push_back(dlc);
  }
  return out;
}

std::vector<DlcDepot> dlc_depots(const Kv& game_info, uint32_t dlc, const Kv& dlc_info, const std::string& language) {
  std::vector<DlcDepot> out;
  const std::vector<std::string> type = split(dlc_info.str("common/type"));
  const Kv* depots = dlc_info.find("depots");
  if (!depots || !has(type, "dlc")) return out;   // a soundtrack installs in a folder of its own
  for (const Kv& d : depots->kids) {
    DlcDepot x;
    x.app = x.dlc = dlc;
    if (!read_depot(d, language, x)) continue;
    const Kv* of_game = game_info.find("depots/" + d.name);
    if (!of_game || !public_manifest(*of_game)) out.push_back(x);
  }
  return out;
}

void dlc_record(Kv& state, const DlcDepot& d) {
  const std::string depot = std::to_string(d.depot), dlc = std::to_string(d.dlc);
  Kv& all = kv_child(state, "InstalledDepots");
  all.is_obj = true;
  const bool is_new = !all.get(depot.c_str());
  Kv& k = kv_child(all, depot.c_str());
  k.is_obj = true;
  const uint64_t before = is_new ? 0 : std::strtoull(k.str("size").c_str(), nullptr, 10);
  kv_child(k, "manifest").value = std::to_string(d.manifest);
  kv_child(k, "size").value = std::to_string(d.size);
  kv_child(k, "dlcappid").value = dlc;
  Kv& total = kv_child(state, "SizeOnDisk");
  total.value = std::to_string(std::strtoull(total.value.c_str(), nullptr, 10) - before + d.size);
  add_to_list(kv_child(state, "sg_depots"), depot);
  add_to_list(kv_child(state, "sg_dlc"), dlc);
}
