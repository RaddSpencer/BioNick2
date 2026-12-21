// Achievements through RecompLauncher (Recomp Achievements, thirdparty/recompachievements). The game's own Xbox 360 achievements: its
// XGIUserWriteAchievements call reaches imports.cpp, which hands the ids here; the names come from the achievement table in the player's own
// executable. Started without RecompLauncher every library call does nothing, and only the unlock file below is kept.
//
// The unlock file: <data root>\achievements\584109DE.toml, in the format ReXGlue games use ([unlocked.<id>] with a filetime). RecompLauncher
// reads that file too, and its Reset sets it aside, so achievements can then be earned again. The console kept these per profile: an
// achievement already in the file isn't reported again when the game writes it again.
//
// Library calls are made on the renderer's swap thread (ach_frame) after ach_init on the main thread, and by ach_shutdown; g_lib keeps them apart.
// Testing: RL_ACH_TEST=1 (without the launcher) writes what would be sent to rl_achievements_test.log.
#include "achievements.h"
#include "paths.h"
#include "settings.h"
#include "version.h"
#include "rl_achievements.h"
#include <windows.h>
#include <algorithm>
#include <atomic>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <mutex>

namespace {
constexpr uint32_t kTable = 0x82B5B080u, kImageEnd = 0x82B90000u;   // the executable's title resource (XDBF) in guest memory, and the end of its image
constexpr const char* kTitle = "584109DE";

std::mutex g_lib;                                // library calls
std::mutex g_lock;                               // the data below
std::vector<uint32_t> g_written;                 // ids the game wrote since the last frame
std::map<uint32_t, uint64_t> g_have;             // id -> FILETIME
std::string g_level;                             // what is being played, as the presence text; empty in the menus
std::atomic<bool> g_loaded{ false };             // the game opened its save to read it since the last frame
std::atomic<bool> g_playing{ false };            // a level is running
std::map<uint32_t, std::string> g_names;
std::vector<AchievementEntry> g_list;            // the table, for the game's own reading of it (set at init)
bool g_ready = false;                            // under g_lib

std::string unlock_path() { return bcr2_data_root() + "\\achievements\\" + kTitle + ".toml"; }

void load_unlocks() {
    FILE* f = fopen(unlock_path().c_str(), "r");
    if (!f) return;
    char line[256]; uint32_t cur = 0;
    while (fgets(line, sizeof line, f)) {
        unsigned id; unsigned long long t;
        if (sscanf(line, " [unlocked.%u]", &id) == 1) { cur = id; g_have.emplace(id, 0); }
        else if (line[0] == '[') cur = 0;
        else if (cur && sscanf(line, " filetime = %llu", &t) == 1) g_have[cur] = t;
    }
    fclose(f);
}
void save_unlocks() {
    const std::string p = unlock_path(), tmp = p + ".tmp";
    CreateDirectoryA((bcr2_data_root() + "\\achievements").c_str(), nullptr);
    FILE* f = fopen(tmp.c_str(), "w");
    bool ok = f != nullptr;
    if (f) {
        for (const auto& [id, t] : g_have) fprintf(f, "[unlocked.%u]\nfiletime = %llu\n\n", id, (unsigned long long)t);
        ok = !ferror(f); if (fclose(f)) ok = false;
    }
    if (!ok || !MoveFileExA(tmp.c_str(), p.c_str(), MOVEFILE_REPLACE_EXISTING)) fprintf(stderr, "[ach] cannot write %s\n", p.c_str());
}

uint16_t be16(const uint8_t* p) { return (uint16_t)(p[0] << 8 | p[1]); }
uint32_t be32(const uint8_t* p) { return (uint32_t)p[0] << 24 | (uint32_t)p[1] << 16 | (uint32_t)p[2] << 8 | p[3]; }

// One entry of an XDBF file: magic, version, entry table size and count, free table size and count, then 18-byte entries.
bool xdbf_entry(const uint8_t* d, size_t size, uint16_t ns, uint64_t id, const uint8_t*& out, size_t& len) {
    const uint64_t base = 24 + (uint64_t)be32(d + 8) * 18 + (uint64_t)be32(d + 16) * 8;
    const uint32_t count = be32(d + 12);
    if (24 + (uint64_t)count * 18 > size) return false;
    for (uint32_t i = 0; i < count; i++) {
        const uint8_t* e = d + 24 + 18 * (size_t)i;
        if (be16(e) != ns || ((uint64_t)be32(e + 2) << 32 | be32(e + 6)) != id) continue;
        const uint64_t at = base + be32(e + 10), n = be32(e + 14);
        if (at + n > size) return false;
        out = d + at; len = (size_t)n;
        return true;
    }
    return false;
}

// The game's list, sent in English: the site keeps one list for all players of the game.
void define_achievements(const uint8_t* guest) {
    const uint8_t* d = guest + kTable; const size_t size = kImageEnd - kTable;
    const uint8_t *ach = nullptr, *str = nullptr; size_t achLen = 0, strLen = 0;
    if (memcmp(d, "XDBF", 4) || !xdbf_entry(d, size, 1, 0x58414348 /* XACH */, ach, achLen) || achLen < 14 ||
        !xdbf_entry(d, size, 3, 1 /* English */, str, strLen) || strLen < 14) { fprintf(stderr, "[ach] the game's achievement table was not found\n"); return; }
    auto strings = [](const uint8_t* s, size_t bytes) {
        std::map<uint16_t, std::string> t;
        size_t p = 14;
        for (int i = be16(s + 12); i > 0 && p + 4 <= bytes; i--) {
            const size_t len = be16(s + p + 2);
            if (p + 4 + len > bytes) break;
            t[be16(s + p)] = std::string((const char*)s + p + 4, len);
            p += 4 + len;
        }
        return t;
    };
    std::map<uint16_t, std::string> text = strings(str, strLen), own = text;   // own: in the language the game runs in, for the game
    if (xdbf_entry(d, size, 3, settings_xlanguage(), str, strLen) && strLen >= 14) own = strings(str, strLen);
    const int count = be16(ach + 12);
    for (int i = 0; i < count && 14 + 36 * (size_t)(i + 1) <= achLen; i++) {
        const uint8_t* a = ach + 14 + 36 * (size_t)i;
        std::string title = text[be16(a + 2)], desc = text[be16(a + 4)];
        while (!desc.empty() && desc.back() == ' ') desc.pop_back();
        g_names[be16(a)] = title;
        g_list.push_back({ be16(a), be32(a + 8), be16(a + 12), be32(a + 16), own[be16(a + 2)], own[be16(a + 4)], own[be16(a + 6)] });
        rl_ach_native_define(be16(a), title.c_str(), desc.c_str(), be16(a + 12));
    }
    fprintf(stderr, "[ach] %zu achievements in the game's table\n", g_names.size());
}

// Why unlocks can't be Ranked right now, or null: God Mode, or a test run that plays by itself or runs its own Lua.
const char* casual_reason() {
    static const bool kTest = getenv("BCR2_AUTOINPUT") || getenv("BCR2_LUARUN");
    if (kTest) return "test_run";
    return settings_god_mode() ? "god_mode" : nullptr;
}
}  // namespace

// Once at start, when the executable's image is in guest memory.
void ach_init(const uint8_t* guest) {
    std::lock_guard<std::mutex> lib(g_lib);
    load_unlocks();
    rl_ach_set_info("", BCR2_VERSION);                                      // no id: the launcher knows which game it started
    define_achievements(guest);
    const int connected = rl_ach_init("x360", nullptr, nullptr);
    for (const auto& [id, t] : g_have) rl_ach_native_earlier(id);
    g_ready = true;
    fprintf(stderr, "[ach] %s; %zu unlocked before\n", connected ? "connected to RecompLauncher" : getenv("RL_SESSION") ? "RecompLauncher's channel is not there yet" : "not started by RecompLauncher", g_have.size());
}

void ach_written(uint32_t id) { std::lock_guard<std::mutex> lk(g_lock); g_written.push_back(id); }
void ach_save_loaded() { if (!g_playing) g_loaded = true; }
void ach_level(const std::string& what) {
    g_playing = !what.empty();
    std::lock_guard<std::mutex> lk(g_lock);
    if (g_level != what) { g_level = what; fprintf(stderr, "[ach] playing: %s\n", what.empty() ? "(menus)" : what.c_str()); }
}
const std::vector<AchievementEntry>& ach_list() { return g_list; }
uint64_t ach_unlocked_at(uint32_t id) { std::lock_guard<std::mutex> lk(g_lock); const auto it = g_have.find(id); return it == g_have.end() ? 0 : std::max<uint64_t>(it->second, 1); }

void ach_frame() {
    static uint32_t frame = 0;
    std::vector<uint32_t> ids; std::string level;
    { std::lock_guard<std::mutex> lk(g_lock); ids.swap(g_written); level = g_level; }
    const char* why = nullptr;
    if (!ids.empty() || frame % 30 == 0) why = casual_reason();             // before g_lib: a restart holds the settings' lock and then takes g_lib
    std::lock_guard<std::mutex> lib(g_lib);
    if (!g_ready) return;
    static int wasConnected = 0; static std::string said;
    const int connected = rl_ach_connected();
    if (connected != wasConnected) {                                         // a new connection hears it again
        wasConnected = connected;
        if (connected) said.clear();
        fprintf(stderr, "[ach] %s RecompLauncher\n", connected ? "connected to" : "disconnected from");
    }
    if (why && said != why) { said = why; rl_ach_casual(why); fprintf(stderr, "[ach] casual: %s\n", why); }
    // The save is read once, at start. Until a level is started, an unlock is said to come from it (Casual), like one right after the load.
    static bool fromSave = false;
    if (g_loaded.exchange(false)) { rl_ach_save_loaded(); fromSave = true; fprintf(stderr, "[ach] save loaded\n"); }
    if (g_playing) fromSave = false;
    bool changed = false;
    for (uint32_t id : ids) {
        const auto name = g_names.find(id);
        const bool had = ach_unlocked_at(id) != 0;
        fprintf(stderr, "[ach] the game wrote achievement %u (%s)%s\n", id, name == g_names.end() ? "not in its table" : name->second.c_str(), had ? ", already unlocked" : "");
        if (had || name == g_names.end()) continue;
        FILETIME ft; GetSystemTimeAsFileTime(&ft);
        { std::lock_guard<std::mutex> lk(g_lock); g_have[id] = (uint64_t)ft.dwHighDateTime << 32 | ft.dwLowDateTime; }
        if (fromSave && !changed) rl_ach_save_loaded();
        rl_ach_native(id);
        changed = true;
    }
    if (changed) save_unlocks();                                             // g_have changes on this thread only
    if (frame++ % 60 == 0) rl_ach_presence(level.empty() ? "In the menus" : level.c_str());
    rl_ach_frame();
}

void ach_shutdown() { std::lock_guard<std::mutex> lib(g_lib); if (g_ready) rl_ach_shutdown(); g_ready = false; }
