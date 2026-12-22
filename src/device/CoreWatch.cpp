#include "CoreWatch.h"

#include <fcntl.h>
#include <unistd.h>

bool CoreWatch::otherCoreStarted() {
    const int fd = open(file_.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return false;
    char buffer[64];
    const ssize_t got = read(fd, buffer, sizeof(buffer));
    close(fd);
    std::string name(buffer, got > 0 ? size_t(got) : 0);
    while (!name.empty() && (name.back() == '\n' || name.back() == '\r' || name.back() == ' ' || name.back() == '\0')) name.pop_back();
    if (name.empty()) return false;
    if (name == "MENU") {
        sawMenu_ = true;
        return false;
    }
    return sawMenu_;
}
