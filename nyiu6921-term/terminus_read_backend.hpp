// terminus_read_backend.hpp — C++ adapter over Terminus krw_kreadbuf/krw_kwritebuf.
//
// Use TerminusReadBackend after a successful krw_init() on an iOS device.
// This header forward-declares the C-linkage krw functions so it can be included
// from pure C++ translation units. For Objective-C++ contexts, including krw.h
// directly also works.
#pragma once
#include <cstddef>
#include <cstdint>

#ifdef __cplusplus
extern "C" {
#endif

// Terminus KRW primitives (C-linkage).  These are defined in krw_api.m and
// exported as FOUNDATION_EXPORT int, which is extern "C" compatible.
int krw_init(void* logger);  // Pass nullptr/NULL for no logging
int krw_deinit(void);
int krw_kreadbuf(uint64_t kaddr, void *output, size_t size);
int krw_kwritebuf(uint64_t kaddr, const void *input, size_t size);

#ifdef __cplusplus
}
#endif

// C++ backend adapter. Compatible with read_buf_paged_mock and write_buf_paged_mock
// from paged_io.hpp, though krw_kreadbuf already handles arbitrary-sized buffers
// internally (via page-aligned 8-byte chunks), so paging here is optional.
class TerminusReadBackend {
public:
    // Returns true iff krw_kreadbuf returns 0 (KRWStatusOK).
    bool read(std::uint64_t address, void *out, std::size_t size) const {
        if (!out || size == 0) return true;
        return krw_kreadbuf(address, out, size) == 0;
    }

    // Returns true iff krw_kwritebuf returns 0.
    bool write(std::uint64_t address, const void *in, std::size_t size) {
        if (!in || size == 0) return true;
        return krw_kwritebuf(address, in, size) == 0;
    }
};
