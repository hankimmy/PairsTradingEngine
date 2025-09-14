#pragma once
#include <cstdlib>
#include <memory>
#include <new>
#include <type_traits>

namespace ohlcv {

inline constexpr std::size_t kCacheLine = 64;

inline std::size_t round_up(std::size_t n, std::size_t a) {
    return (n + (a - 1)) & ~(a - 1);
}

template <class T>
struct AlignedFree {
    void operator()(T* p) const noexcept { std::free(p); }
};

template <class T>
using aligned_uptr = std::unique_ptr<T[], AlignedFree<T>>;

template <class T>
aligned_uptr<T> aligned_alloc_array(std::size_t count, std::size_t alignment = kCacheLine) {
    const std::size_t bytes = round_up(count * sizeof(T), alignment);
    void* ptr = std::aligned_alloc(alignment, bytes);
    if (!ptr) throw std::bad_alloc{};
    return aligned_uptr<T>(static_cast<T*>(ptr));
}

} // namespace ohlcv
