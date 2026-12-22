// Host-side checks for working beside Zaparoo Core: the GUI names the game it starts in /tmp/ACTIVEGAME (ActiveGame, Launcher), and it
// notices when another program started a core (CoreWatch).
//
// Build and run:  make -C tests

#include <cstdio>
#include <cstdlib>
#include <fcntl.h>
#include <fstream>
#include <iterator>
#include <string>
#include <sys/stat.h>
#include <unistd.h>

#include "ActiveGame.h"
#include "CoreWatch.h"
#include "Launcher.h"
#include "Library.h"

namespace {

int failures = 0;

void check(bool condition, const char *what) {
    std::printf("%-78s %s\n", what, condition ? "ok" : "FAILED");
    if (!condition) ++failures;
}

void write(const std::string &path, const std::string &content) {
    std::ofstream(path, std::ios::binary | std::ios::trunc) << content;
}

std::string read(const std::string &path) {
    std::ifstream in(path, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}

bool exists(const std::string &path) { return access(path.c_str(), F_OK) == 0; }

ino_t inode(const std::string &path) {
    struct stat info {};
    return stat(path.c_str(), &info) == 0 ? info.st_ino : 0;
}

// A zip with one stored, empty file: enough for Archive, which only reads the central directory.
std::string zipHolding(const std::string &name) {
    const auto u16 = [](unsigned v) { return std::string{char(v & 0xFF), char(v >> 8 & 0xFF)}; };
    const auto u32 = [&](unsigned v) { return u16(v & 0xFFFF) + u16(v >> 16); };
    const std::string central = std::string("PK\x01\x02", 4) + std::string(24, '\0') + u16(unsigned(name.size())) + std::string(16, '\0') + name;
    return central + std::string("PK\x05\x06", 4) + std::string(4, '\0') + u16(1) + u16(1) + u32(unsigned(central.size())) + u32(0) + u16(0);
}

void testReport(const std::string &dir) {
    const std::string file = dir + "/ACTIVEGAME";

    check(!ActiveGame::report("/media/fat/games/NES/Game.nes", file), "no tracker file: nothing is reported");
    check(!exists(file), "no tracker file: none is created");

    write(file, "/media/fat/games/SNES/A much longer name than the next one.sfc");
    const ino_t before = inode(file);
    check(ActiveGame::report("/media/fat/games/NES/Game.nes", file), "a tracker file: the game is reported");
    check(read(file) == "/media/fat/games/NES/Game.nes", "the file holds the path and nothing else");
    check(inode(file) == before, "the file is written in place, so a watch on it stays valid");
}

void testLauncher(const std::string &dir) {
    const std::string fifo = dir + "/cmd", active = dir + "/ACTIVE2";
    mkfifo(fifo.c_str(), 0600);
    const int reader = open(fifo.c_str(), O_RDONLY | O_NONBLOCK);
    const auto commands = [&] {
        char buffer[4096];
        const ssize_t got = ::read(reader, buffer, sizeof(buffer));
        return got > 0 ? std::string(buffer, size_t(got)) : std::string();
    };
    write(active, "");

    GameSystem console;
    console.name = "Mega Drive";
    console.core = "_Console/MegaDrive";
    console.romExts = {".md"};
    Game game;
    game.name = "Game";

    Launcher launcher(fifo, active);

    game.path = dir + "/Game.md";
    write(game.path, "x");
    check(launcher.launchGame(console, game) && read(active) == game.path, "a plain ROM is reported by its path");
    check(commands() == std::string("load_core ") + Launcher::kMglPath + "\n", "and the core is still started through the MGL");

    game.path = dir + "/Zipped.zip";
    write(game.path, zipHolding("Zipped (USA).md"));
    check(launcher.launchGame(console, game) && read(active) == game.path + "/Zipped (USA).md", "a zipped ROM is reported with the file inside the zip");
    commands();

    GameSystem discs = console;
    discs.discBased = true;
    discs.fileType = 's';
    game.path = dir + "/Disc game";
    mkdir(game.path.c_str(), 0700);
    write(game.path + "/Disc game.cue", "x");
    check(launcher.launchGame(discs, game) && read(active) == game.path + "/Disc game.cue", "a disc game is reported by its disc image, not its folder");
    commands();

    GameSystem arcade;
    arcade.name = "Arcade";
    arcade.isArcade = true;
    game.path = dir + "/Arcade game.mra";
    write(game.path, "x");
    check(launcher.launchGame(arcade, game) && read(active) == game.path, "an arcade game is reported by its .mra");
    commands();

    write(active, "");
    check(launcher.launchArcade(game.path, "Arcade game") && read(active) == game.path, "a game of Extra Cores (launchArcade) is reported too");
    commands();

    write(active, "");
    check(launcher.launchGame(arcade, game, Launcher::Report::No) && read(active).empty(), "attract mode's first game is started but not reported");
    check(!commands().empty(), "and its command was sent");

    launcher.setDryRun(true);
    check(launcher.launchGame(arcade, game) && read(active).empty(), "a dry run reports nothing");
    launcher.setDryRun(false);

    game.path = dir + "/gone.mra";
    check(!launcher.launchGame(arcade, game) && read(active).empty(), "a launch that fails reports nothing");

    close(reader);
    unlink(fifo.c_str());
    game.path = dir + "/Game.md";
    check(!launcher.launchGame(console, game) && read(active).empty(), "a command that cannot be sent reports nothing");
}

void testCoreWatch(const std::string &dir) {
    const std::string file = dir + "/CORENAME";

    CoreWatch watch(file);
    check(!watch.otherCoreStarted(), "no CORENAME yet: no core was started");
    write(file, "MENU");
    check(!watch.otherCoreStarted(), "the menu core: the GUI stays");
    write(file, "");
    check(!watch.otherCoreStarted(), "an empty file is Main rewriting it, not a core");
    write(file, "MENU\n");
    check(!watch.otherCoreStarted(), "the menu again, with a line end: the GUI stays");
    write(file, "SNES");
    check(watch.otherCoreStarted(), "another core after the menu: it was started by someone else");

    CoreWatch late(file);
    check(!late.otherCoreStarted(), "a GUI started by hand over a running core is left alone");
    write(file, "MENU");
    check(!late.otherCoreStarted(), "until the menu was seen");
    write(file, "Genesis");
    check(late.otherCoreStarted(), "after that a core counts");
}

}  // namespace

int main() {
    char pattern[] = "/tmp/zaparoo-test-XXXXXX";
    const char *made = mkdtemp(pattern);
    if (!made) { std::perror("mkdtemp"); return 1; }
    const std::string dir = made;

    testReport(dir);
    testLauncher(dir);
    testCoreWatch(dir);

    if (std::system(("rm -rf '" + dir + "'").c_str()) != 0) std::printf("could not remove %s\n", dir.c_str());
    std::printf("\n%s\n", failures ? "FAILED" : "all ok");
    return failures ? 1 : 0;
}
