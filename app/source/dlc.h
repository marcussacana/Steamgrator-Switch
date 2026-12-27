// Two kinds of owned DLCs that the core's installer leaves out:
// - The depot is in the info of the DLC's own app ("hasdepotsindlc"). The core only sees the game's list.
// - The depot is in the game's list, but the license names just the DLC's app and not the depot.
// No app state here, so it can be tested on the PC.
#pragma once
#include <cstdint>
#include <set>
#include <string>
#include <vector>
#include "kv.h"

// app: the one whose info lists the depot.
struct DlcDepot { uint32_t dlc = 0, depot = 0, app = 0; uint64_t manifest = 0, size = 0; };

// From the game's list: Windows depots of owned DLCs that aren't in state, the "AppState" the core just wrote.
std::vector<DlcDepot> dlc_left_out(uint32_t game, const Kv& game_info, const Kv& state, const std::set<uint32_t>& owned,
                                   const std::string& language);

// The owned DLCs of the game that may have depots of their own. disabled: UserConfig/DisabledDLC of the manifest.
std::vector<uint32_t> dlc_candidates(const Kv& game_info, const std::set<uint32_t>& owned, const std::string& disabled);
// The Windows depots of one of them. Leaves out what the game's own list already offers.
std::vector<DlcDepot> dlc_depots(const Kv& game_info, uint32_t dlc, const Kv& dlc_info, const std::string& language);
void dlc_record(Kv& state, const DlcDepot& d);
