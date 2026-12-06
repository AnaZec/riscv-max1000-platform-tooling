#pragma once

#include <cstddef>
#include <string>

// Adapted from the MAX1000 Waf loader credited to Milos Subotic (MIT).
class UART {
public:
    UART(const std::string& device, int baud_rate);
    ~UART();

    UART(const UART&) = delete;
    UART& operator=(const UART&) = delete;

    void write(const void* buffer, std::size_t count);
    void read(void* buffer, std::size_t count);
    void drain();

private:
    void wait_ready(short event, const char* operation) const;

    int fd_;
};
