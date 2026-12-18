# Board-specific configuration system (`src/board_config/`)

This directory holds **every configuration override** that gets baked into the single firmware image.  
At boot the device supplies four values

```
variant : String     e.g. "variant_A"
minor   : uint32_t      e.g. 1
fix     : uint32_t      e.g. 0
batch   : uint32_t      e.g. 12
```

and the firmware selects, **per field**, the most-specific value following

```
DEFAULT  →  Variant  →  (minor,fix)  →  Batch
```

Everything below explains how to extend or tweak that tree.

---

## 1.  One place to add new parameters

File | What it does
---- | ------------
`param_list.h` | **Single source of truth.** Add one line `X(type, name, default)` and rebuild.
All structs/merge helpers are generated from this list.

> **Never edit** `config_structs.h` or `merge_layer.h` – they already expand the macro list.

---

## 2.  Adding a new override (“layer”)

```
src/board_config/
└─ <variant>/
    ├─ general.h                    ← always exists
    └─ v<minor>_<fix>/              ← create if needed
        ├─ general.h               ← version-wide tweaks
        └─ batch_<batch>.h         ← batch-only tweaks
```

### Template

```cpp
#pragma once
#include "../config_structs.h"          // adjust relative path depth

/*  !!!  UNIQUE symbol name  (used in the auto-catalogue)  !!!   */
extern const ConfigLayer LAYER_TESTVARIANT_V1_3_BATCH0;
const ConfigLayer LAYER_TESTVARIANT_V1_3_BATCH0 = {
    .exampleValue = TinyOpt<float>(1.12f)   // only fields you need
};
```

* **Symbol name**: must be unique in the whole binary.  
  A simple rule: `LAYER_<VARIANT>_V<minor>_<fix>_BATCH<batch>`.
* **Only set what changes** – omit every unchanged field.

> The directory path tells the generator which variant / version / batch this
> layer belongs to; the filename does **not** matter.

---

## 3.  Generate / update the catalogue

The script `tools/board_id/generate_catalog.py` scans `src/board_config/` and writes
`src/board_config/config_catalog.cpp`.

* **PlatformIO** already runs it automatically via  
  `extra_scripts = pre:tools/board_id/generate_catalog.py`
* If you add layers manually, run the script once or just build again.

No hand edits to `config_catalog.cpp` – it is **over-written every build**.

---

## 4. reading a value at runtime

The values con be read from the singleton
```
BoardConfig::instance().getParameters().imcu_uart_no_rs485
```


---

## 5.  Gotchas & tips

* **Header include path**: use `../` or `../../` as needed so the layer header
  can `#include "../config_structs.h"`.
* **Keep names in sync**: the *folder* name defines the variant string the
  factory writes. E.g. folder `variant_A` matches `variant = "variant_A"`.
* **Unique symbols**: collisions cause link errors. Stick to the `LAYER_…` pattern.
* **Defaults live in `Config`** (`config_structs.h`). a value is not defined in a more specific config, those values will apply

---

## Cheat-sheet

Task | Steps
---- | -----
Add parameter | Edit **one line** in `param_list.h`.
Variant-wide tweak | Add/modify `<variant>/general.h`.
Version tweak | Create `<variant>/vM_F/general.h`.
Batch tweak | Create `<variant>/vM_F/batch_B.h`.
Rebuild | `pio run` (auto-runs the generator) – done.

Happy shipping!
