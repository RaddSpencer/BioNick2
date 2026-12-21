// Achievements through RecompLauncher (achievements.cpp)
#pragma once
#include <cstdint>
#include <string>
#include <vector>
// The game's table, as the console listed it: strings in UTF-8, in the game's language
struct AchievementEntry { uint32_t id, image, gamerscore, flags; std::string title, unlocked, locked; };
const std::vector<AchievementEntry>& ach_list();
uint64_t ach_unlocked_at(uint32_t id);       // FILETIME, 0 while it is locked (any thread)
void ach_init(const uint8_t* guest);         // main thread, once the executable is in guest memory (guest: address 0)
void ach_frame();                            // renderer's swap, once per frame
void ach_written(uint32_t id);               // the game unlocked an achievement (any thread)
void ach_save_loaded();                      // the game opened its save to read it (any thread)
void ach_level(const std::string& what);     // what is being played, or empty in the menus (the game's Lua thread)
void ach_shutdown();                         // any thread, before a restarted copy takes over
