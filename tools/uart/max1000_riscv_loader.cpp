// Adapted from the MAX1000 Waf loader credited to Milos Subotic (MIT).
#include "UART.hpp"

#include <array>
#include <charconv>
#include <cstdint>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string_view>
#include <system_error>
#include <vector>

namespace {

constexpr std::uint8_t read_command = 0x40;
constexpr std::uint8_t write_command = 0x80;
constexpr std::uint32_t firmware_address = 0x00000000;
constexpr std::uint32_t reset_address = 0x11000000;
constexpr std::uint32_t bram_size = 0x4000;
constexpr std::streamoff firmware_capacity = 0x3000;
constexpr std::size_t word_size = 4;

void usage(std::ostream& output)
{
    output
        << "Usage:\n"
        << "  max1000_riscv_loader <device> <baud> upload <firmware.bin>\n"
        << "  max1000_riscv_loader <device> <baud> read <BRAM-address>\n"
        << "  max1000_riscv_loader <device> <baud> write <address> <word>\n"
        << "Use decimal numbers or a 0x prefix for hexadecimal.\n"
        << "Write 1 to 0x11000000 to hold CPU reset and 0 to release it.\n";
}

std::uint32_t parse_number(std::string_view text, const char* name)
{
    int base = 10;
    if (text.starts_with("0x") || text.starts_with("0X")) {
        text.remove_prefix(2);
        base = 16;
    }

    std::uint32_t value{};
    const auto* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value, base);
    if (result.ec != std::errc{} || result.ptr != end) {
        throw std::invalid_argument(std::string("Invalid ") + name);
    }
    return value;
}

void check_bram_word(std::uint32_t address)
{
    if (address % word_size != 0 || address > bram_size - word_size) {
        throw std::invalid_argument("BRAM address must be 4-byte aligned and below 0x00004000");
    }
}

std::array<std::uint8_t, word_size> encode_word(std::uint32_t word)
{
    return {
        static_cast<std::uint8_t>(word),
        static_cast<std::uint8_t>(word >> 8),
        static_cast<std::uint8_t>(word >> 16),
        static_cast<std::uint8_t>(word >> 24),
    };
}

void send_header(UART& uart, std::uint8_t command, std::uint32_t address,
                 std::size_t count)
{
    const auto address_bytes = encode_word(address);
    const std::array<std::uint8_t, 8> header{
        command,
        static_cast<std::uint8_t>(count),
        static_cast<std::uint8_t>(count >> 8),
        static_cast<std::uint8_t>(count >> 16),
        address_bytes[0], address_bytes[1], address_bytes[2], address_bytes[3],
    };
    uart.write(header.data(), header.size());
}

void write_word(UART& uart, std::uint32_t address, std::uint32_t word)
{
    const auto bytes = encode_word(word);
    send_header(uart, write_command, address, bytes.size());
    uart.write(bytes.data(), bytes.size());
}

std::uint32_t read_word(UART& uart, std::uint32_t address)
{
    std::array<std::uint8_t, word_size> bytes{};
    send_header(uart, read_command, address, bytes.size());
    uart.read(bytes.data(), bytes.size());
    return static_cast<std::uint32_t>(bytes[0]) |
           (static_cast<std::uint32_t>(bytes[1]) << 8) |
           (static_cast<std::uint32_t>(bytes[2]) << 16) |
           (static_cast<std::uint32_t>(bytes[3]) << 24);
}

std::vector<std::uint8_t> read_firmware(const char* path)
{
    std::ifstream file(path, std::ios::binary | std::ios::ate);
    if (!file) {
        throw std::runtime_error(std::string("Cannot open BIN: ") + path);
    }

    const std::streamoff size = file.tellg();
    if (size <= 0 || size > firmware_capacity) {
        throw std::runtime_error("BIN must contain 1 to 12288 bytes");
    }
    const auto unpadded_size = static_cast<std::size_t>(size);
    const auto padded_size = (unpadded_size + word_size - 1) / word_size * word_size;
    std::vector<std::uint8_t> firmware(padded_size, 0);

    file.seekg(0);
    if (!file.read(reinterpret_cast<char*>(firmware.data()), size)) {
        throw std::runtime_error("Cannot read the complete BIN");
    }
    return firmware;
}

void upload(UART& uart, const std::vector<std::uint8_t>& firmware)
{
    write_word(uart, reset_address, 1);

    send_header(uart, write_command, firmware_address, firmware.size());
    uart.write(firmware.data(), firmware.size());

    std::vector<std::uint8_t> readback(firmware.size());
    send_header(uart, read_command, firmware_address, readback.size());
    uart.read(readback.data(), readback.size());
    if (readback != firmware) {
        throw std::runtime_error("BRAM readback mismatch. The CPU reset release was skipped.");
    }

    write_word(uart, reset_address, 0);
    uart.drain();
    std::cout << "Verified " << firmware.size()
              << " bytes at 0x00000000 and sent CPU reset release.\n";
}

}  // namespace

int main(int argc, char** argv)
{
    if (argc == 2 && std::string_view(argv[1]) == "--help") {
        usage(std::cout);
        return 0;
    }
    if (argc < 5 || argc > 6) {
        usage(std::cerr);
        return 1;
    }

    try {
        const auto baud = parse_number(argv[2], "baud rate");
        if (baud == 0 || baud > static_cast<std::uint32_t>(std::numeric_limits<int>::max())) {
            throw std::invalid_argument("Invalid baud rate");
        }

        const std::string_view command = argv[3];
        if (command == "upload" && argc == 5) {
            const auto firmware = read_firmware(argv[4]);
            UART uart(argv[1], static_cast<int>(baud));
            upload(uart, firmware);
        } else if (command == "read" && argc == 5) {
            const auto address = parse_number(argv[4], "address");
            check_bram_word(address);
            UART uart(argv[1], static_cast<int>(baud));
            const auto word = read_word(uart, address);
            std::cout << "BRAM[0x" << std::hex << std::setfill('0') << std::setw(8)
                      << address << "] = 0x" << std::setw(8) << word << '\n';
        } else if (command == "write" && argc == 6) {
            const auto address = parse_number(argv[4], "address");
            const auto word = parse_number(argv[5], "word");
            if (address == reset_address) {
                if (word > 1) {
                    throw std::invalid_argument("CPU reset takes a 0 or 1 word");
                }
            } else {
                check_bram_word(address);
            }
            UART uart(argv[1], static_cast<int>(baud));
            write_word(uart, address, word);
            uart.drain();
            std::cout << "UART write sent.\n";
        } else {
            throw std::invalid_argument("Unknown command or wrong number of arguments. See --help.");
        }
    } catch (const std::exception& error) {
        std::cerr << "Error: " << error.what() << '\n';
        return 1;
    }
    return 0;
}
