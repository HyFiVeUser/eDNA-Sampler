#pragma once
#include <stdint.h>

/* Small constexpr "optional" that is only +1 byte over the raw type */
template <typename T>
struct TinyOpt {
    T value{};
    bool is_set{false};

    constexpr TinyOpt() = default;
    constexpr TinyOpt(T v) : value(v), is_set(true) {}
};
