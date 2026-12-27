#include <array>
#include <cstddef>
#include <cstdint>
#include <cstring>
#include <iostream>
#include "paged_io.hpp"

// Mock-only analogue of the shape KFD call sites need. Addresses are offsets
// into this process-local array, never kernel virtual addresses.
class MockReadBackend {
public:
    static constexpr std::uint64_t kBase = 0x1000;
    static constexpr std::size_t   kSize = 0x4000;

    bool read(std::uint64_t address, void *out, std::size_t size) const {
        if (out == nullptr || address < kBase) return false;
        const auto offset = static_cast<std::size_t>(address - kBase);
        if (offset > kSize || size > kSize - offset) return false;
        std::memcpy(out, bytes_.data() + offset, size);
        return true;
    }

    // Plant test data at an address inside the window before reading it back.
    bool seed(std::uint64_t address, const void *in, std::size_t size) {
        if (in == nullptr || address < kBase) return false;
        const auto offset = static_cast<std::size_t>(address - kBase);
        if (offset > kSize || size > kSize - offset) return false;
        std::memcpy(bytes_.data() + offset, in, size);
        return true;
    }

private:
    std::array<std::uint8_t, kSize> bytes_{};
};

int main() {
    MockReadBackend backend;

    // addr 0x2ffb (kBase + 0x1ffb) sits 5 bytes before the 0x3000 page
    // boundary (PAGED_IO_PAGE_SIZE = 0x1000), so the 11-byte read is split
    // across two chunks and exercises the paging loop in read_buf_paged_mock.
    constexpr std::uint64_t addr = MockReadBackend::kBase + 0x1ffb;
    constexpr std::array<std::uint8_t, 11> expected{
        0x54, 0x65, 0x72, 0x6d, 0x69, 0x6e, 0x75, 0x73, 0x2d, 0x6d, 0x6f};
    std::array<std::uint8_t, expected.size()> observed{};

    // 1. Seed then round-trip through the paged adapter.
    if (!backend.seed(addr, expected.data(), expected.size())) return 1;
    if (!read_buf_paged_mock(backend, addr, observed.data(), observed.size()))
        return 2;
    if (observed != expected) return 3;

    // 2. One byte before the accessible window must fail.
    if (read_buf_paged_mock(backend, MockReadBackend::kBase - 1,
                            observed.data(), 1)) return 4;

    // 3. One byte at the closed upper end must fail.
    if (read_buf_paged_mock(backend, MockReadBackend::kBase + MockReadBackend::kSize,
                            observed.data(), 1)) return 5;

    std::cout << "PASS: mock-only adapter tests\n";
    return 0;
}
