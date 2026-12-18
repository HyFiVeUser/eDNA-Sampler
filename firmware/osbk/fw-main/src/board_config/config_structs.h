#pragma once
#include "tiny_opt.h"
#include "param_list.h"

/* ---------------- fully-populated runtime struct ---------------- */
struct Config {
#define X(type, name, def) type name = def;
    PARAM_LIST
#undef X
};

/* --------------- “layer” struct: only overrides are set ---------- */
struct ConfigLayer {
#define X(type, name, def) TinyOpt<type> name;
    PARAM_LIST
#undef X
};
