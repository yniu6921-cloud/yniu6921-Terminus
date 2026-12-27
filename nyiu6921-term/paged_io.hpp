// paged_io.hpp — page-aligned chunked read/write over a generic backend.
//
// Backend contract (compile-time duck typing):
//   bool read(uint64_t address, void *out, size_t size) const;
//   bool write(uint64_t address, const void *in, size_t size);  // for writes
//
// The page granularity is set by PAGED_IO_PAGE_SIZE (default 0x1000).
// Override before including this header when targeting a different granularity.
#pragma once
#include <cstddef>
#include <cstdint>

#ifndef PAGED_IO_PAGE_SIZE
#define PAGED_IO_PAGE_SIZE 0x1000u
#endif

template <typename Backend>
inline bool read_buf_paged_mock(const Backend &backend,
                                std::uint64_t addr,
                                void *out,
                                std::size_t size) {
    if (!out || size == 0) return true;
    auto *dst = static_cast<std::uint8_t *>(out);
    std::size_t remaining = size;
    while (remaining > 0) {
        const std::size_t page_off =
            static_cast<std::size_t>(addr & (PAGED_IO_PAGE_SIZE - 1u));
        std::size_t chunk = PAGED_IO_PAGE_SIZE - page_off;
        if (chunk > remaining) chunk = remaining;
        if (!backend.read(addr, dst, chunk)) return false;
        addr      += chunk;
        dst       += chunk;
        remaining -= chunk;
    }
    return true;
}

template <typename Backend>
inline bool write_buf_paged_mock(Backend &backend,
                                 std::uint64_t addr,
                                 const void *in,
                                 std::size_t size) {
    if (!in || size == 0) return true;
    const auto *src = static_cast<const std::uint8_t *>(in);
    std::size_t remaining = size;
    while (remaining > 0) {
        const std::size_t page_off =
            static_cast<std::size_t>(addr & (PAGED_IO_PAGE_SIZE - 1u));
        std::size_t chunk = PAGED_IO_PAGE_SIZE - page_off;
        if (chunk > remaining) chunk = remaining;
        if (!backend.write(addr, src, chunk)) return false;
        addr      += chunk;
        src       += chunk;
        remaining -= chunk;
    }
    return true;
}
