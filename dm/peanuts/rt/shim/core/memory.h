
#pragma once

#include <cstddef>
#include <cstdint>
#include <string>

#include "common/common_types.h"

namespace Core::Memory {

constexpr u64 YUZU_PAGEBITS = 12;
constexpr u64 YUZU_PAGESIZE = 1ULL << YUZU_PAGEBITS;
constexpr u64 YUZU_PAGEMASK = YUZU_PAGESIZE - 1;

struct Backend {
    void* user{};

    bool (*read)(
        void* user,
        u64 addr,
        void* buf,
        std::size_t len
    ){};

    bool (*write)(
        void* user,
        u64 addr,
        const void* buf,
        std::size_t len
    ){};

    u8* (*pointer_at)(
        void* user,
        u64 addr,
        std::size_t len
    ){};
};

class Memory {
public:
    Memory() = default;

    explicit Memory(Backend backend_)
        : backend{backend_} {}

    void SetBackend(Backend backend_) {
        backend = backend_;
    }

    [[nodiscard]]
    bool IsValidVirtualAddressRange(VAddr base, u64 size) const {
        if (size == 0)
            return true;

        if (!backend.read && !backend.pointer_at)
            return false;

        if (base > UINT64_MAX - (size - 1))
            return false;

        if (backend.pointer_at &&
            backend.pointer_at(backend.user, base,
                               static_cast<std::size_t>(size))) {
            return true;
        }

        return false;
    }

    [[nodiscard]]
    u8* GetPointerSilent(VAddr vaddr) {
        if (!backend.pointer_at)
            return nullptr;

        return backend.pointer_at(backend.user, vaddr, 1);
    }

    bool ReadBlock(
        VAddr src_addr,
        void* dest_buffer,
        std::size_t size
    ) {
        if (size == 0)
            return true;

        if (!dest_buffer || !backend.read)
            return false;

        if (src_addr > UINT64_MAX - (size - 1))
            return false;

        return backend.read(
            backend.user,
            src_addr,
            dest_buffer,
            size
        );
    }

    bool WriteBlock(
        VAddr dest_addr,
        const void* src_buffer,
        std::size_t size
    ) {
        if (size == 0)
            return true;

        if (!src_buffer || !backend.write)
            return false;

        if (dest_addr > UINT64_MAX - (size - 1))
            return false;

        return backend.write(
            backend.user,
            dest_addr,
            src_buffer,
            size
        );
    }

    [[nodiscard]]
    std::string ReadCString(
        VAddr vaddr,
        std::size_t max_length
    ) {
        std::string result;
        result.reserve(max_length);

        for (std::size_t i = 0; i < max_length; ++i) {
            u8 value{};

            if (!ReadBlock(vaddr + i, &value, 1))
                break;

            if (value == 0)
                break;

            result.push_back(static_cast<char>(value));
        }

        return result;
    }

private:
    Backend backend{};
};

} // namespace Core::Memory
