// Check the framebuffer and touch panel without taking ownership of either.
// Adapted from Kobalt's device_info.cpp (MIT, see LICENSE.kobalt).
#include "../kindle/qpa/framebuffer.h"
#include "../kindle/qpa/touch_probe.h"
#include <QCoreApplication>
#include <QFile>
#include <cstdio>
#include <fcntl.h>
#include <unistd.h>

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    if (argc != 2) {
        std::fprintf(stderr, "Usage: preflight DISPLAY_PROFILE\n");
        return 2;
    }
    kindle::display::Display display;
    if (!display.open(argv[1], true)) {
        std::fprintf(stderr, "%s\n", qPrintable(display.error()));
        return 1;
    }
    for (const auto &path : kindle::touchDevices()) {
        const int fd = ::open(QFile::encodeName(path).constData(), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0)
            continue;
        kindle::TouchAxes touch;
        const bool usable = kindle::readTouchAxes(fd, touch);
        ::close(fd);
        if (usable)
            return 0;
    }
    std::fprintf(stderr, "No usable Kindle multitouch device.\n");
    return 1;
}
