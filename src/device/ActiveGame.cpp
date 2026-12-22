#include "ActiveGame.h"

#include <fcntl.h>
#include <unistd.h>

namespace ActiveGame {

bool report(const std::string &gamePath, const std::string &file) {
    const int fd = open(file.c_str(), O_WRONLY | O_TRUNC | O_CLOEXEC);   // no O_CREAT: the file is Zaparoo's
    if (fd < 0) return false;
    const ssize_t written = write(fd, gamePath.data(), gamePath.size());
    close(fd);
    return written == ssize_t(gamePath.size());
}

}  // namespace ActiveGame
