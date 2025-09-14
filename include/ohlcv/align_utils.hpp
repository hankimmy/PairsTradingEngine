#pragma once
#include <memory>
#include <new>

namespace ohlcv {

inline constexpr std::size_t kCacheLine = 128;

template <class T>
struct AlignedDelete {
    std::size_t alignment{alignof(T)};
    void operator()(T* p) const noexcept {
        if (!p) return;
        ::operator delete[](p, std::align_val_t{alignment});
    }
};

template <class T>
using aligned_uptr = std::unique_ptr<T[], AlignedDelete<T>>;

template <class T>
aligned_uptr<T> aligned_alloc_array(std::size_t count, std::size_t alignment = kCacheLine) {
    if (alignment < alignof(T)) alignment = alignof(T);
    T* ptr = static_cast<T*>(::operator new[](count * sizeof(T), std::align_val_t{alignment}));
    return aligned_uptr<T>(ptr, AlignedDelete<T>{alignment});
}

} // namespace ohlcv
