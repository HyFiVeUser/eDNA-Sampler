#pragma once
#include "config_structs.h"

template <typename T>
static inline void mergeField(T &dst, const TinyOpt<T> &src) {
    if (src.is_set)
        dst = src.value;
}

static inline void applyLayer(Config &dst, const ConfigLayer &src) {
#define X(type, name, def) mergeField(dst.name, src.name);
    PARAM_LIST
#undef X
}
