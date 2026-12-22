#pragma once

#include <string>

// Tells Zaparoo Core which game the GUI started. Zaparoo watches /tmp/ACTIVEGAME for the path of the running game. Without this it has to work the
// game out from what Main_MiSTer writes, and there a game inside a zip gets lost.
namespace ActiveGame {

constexpr const char *kFile = "/tmp/ACTIVEGAME";

// Writes the full path of the game (`<file>.zip/<file inside>` for a zipped one). Only when the file is there already: Zaparoo creates it when it
// starts, so without Zaparoo nothing is written. The file is written in place, since a rename would end Zaparoo's watch on it.
bool report(const std::string &gamePath, const std::string &file = kFile);

}  // namespace ActiveGame
