#include "UART.hpp"

#include <cerrno>
#include <cstdint>
#include <stdexcept>
#include <system_error>

#include <fcntl.h>
#include <poll.h>
#include <sys/file.h>
#include <termios.h>
#include <unistd.h>

namespace {

constexpr int idle_timeout_ms = 2000;

speed_t baud_code(int baud_rate)
{
    switch (baud_rate) {
    case 1200: return B1200;
    case 2400: return B2400;
    case 4800: return B4800;
    case 9600: return B9600;
    case 19200: return B19200;
    case 38400: return B38400;
    case 57600: return B57600;
    case 115200: return B115200;
    case 230400: return B230400;
    case 460800: return B460800;
    case 500000: return B500000;
    case 576000: return B576000;
    case 921600: return B921600;
    case 1000000: return B1000000;
    case 1152000: return B1152000;
    case 1500000: return B1500000;
    case 2000000: return B2000000;
    case 2500000: return B2500000;
    case 3000000: return B3000000;
    case 3500000: return B3500000;
    case 4000000: return B4000000;
    default: throw std::invalid_argument("Unsupported UART baud rate");
    }
}

[[noreturn]] void fail(const std::string& operation)
{
    throw std::system_error(errno, std::generic_category(), operation);
}

}  // namespace

UART::UART(const std::string& device, int baud_rate)
{
    const speed_t speed = baud_code(baud_rate);
    fd_ = ::open(device.c_str(), O_RDWR | O_NOCTTY | O_NONBLOCK | O_CLOEXEC);
    if (fd_ < 0) {
        fail("Open " + device);
    }

    try {
        if (::flock(fd_, LOCK_EX | LOCK_NB) < 0) {
            fail("Lock " + device);
        }

        termios options{};
        if (::tcgetattr(fd_, &options) < 0) {
            fail("Read UART settings");
        }
        ::cfmakeraw(&options);
        options.c_cflag &= ~(CSTOPB | CRTSCTS);
        options.c_cflag |= CLOCAL | CREAD;
        options.c_cc[VMIN] = 1;
        options.c_cc[VTIME] = 0;

        if (::cfsetispeed(&options, speed) < 0 ||
            ::cfsetospeed(&options, speed) < 0 ||
            ::tcsetattr(fd_, TCSANOW, &options) < 0 ||
            ::tcflush(fd_, TCIFLUSH) < 0) {
            fail("Configure UART");
        }
    } catch (...) {
        ::close(fd_);
        throw;
    }
}

UART::~UART()
{
    ::close(fd_);
}

void UART::wait_ready(short event, const char* operation) const
{
    pollfd descriptor{fd_, event, 0};
    int result;
    do {
        result = ::poll(&descriptor, 1, idle_timeout_ms);
    } while (result < 0 && errno == EINTR);

    if (result < 0) {
        fail(operation);
    }
    if (result == 0) {
        throw std::runtime_error(std::string(operation) + " timed out");
    }
    if ((descriptor.revents & event) == 0) {
        throw std::runtime_error(std::string(operation) + " lost the serial connection");
    }
}

void UART::write(const void* buffer, std::size_t count)
{
    auto* bytes = static_cast<const std::uint8_t*>(buffer);
    while (count != 0) {
        wait_ready(POLLOUT, "UART write");
        const ssize_t written = ::write(fd_, bytes, count);
        if (written < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            fail("UART write");
        }
        if (written == 0) {
            throw std::runtime_error("UART write made no progress");
        }

        const auto length = static_cast<std::size_t>(written);
        bytes += length;
        count -= length;
    }
}

void UART::read(void* buffer, std::size_t count)
{
    auto* bytes = static_cast<std::uint8_t*>(buffer);
    while (count != 0) {
        wait_ready(POLLIN, "UART read");
        const ssize_t received = ::read(fd_, bytes, count);
        if (received < 0) {
            if (errno == EINTR || errno == EAGAIN || errno == EWOULDBLOCK) {
                continue;
            }
            fail("UART read");
        }
        if (received == 0) {
            throw std::runtime_error("UART read reached the end of the serial stream");
        }

        const auto length = static_cast<std::size_t>(received);
        bytes += length;
        count -= length;
    }
}

void UART::drain()
{
    while (::tcdrain(fd_) < 0) {
        if (errno != EINTR) {
            fail("Drain UART output");
        }
    }
}
