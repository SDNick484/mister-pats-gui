#pragma once

#include <string>

// Notices that another program (Zaparoo, a script) started a core while the GUI is on screen. Main_MiSTer does not end the GUI then, and the GUI would
// keep the controllers from the game. Reads the core name Main publishes, a file in RAM.
class CoreWatch {
public:
    explicit CoreWatch(const std::string &coreNameFile = "/tmp/CORENAME") : file_(coreNameFile) {}

    // True once a core other than the menu runs. Only after the menu core was seen: a GUI started by hand over a running core stays.
    // An empty or missing file says nothing, because Main empties it before it writes the new name.
    bool otherCoreStarted();

private:
    std::string file_;
    bool sawMenu_ = false;
};
