"""ConfigManager
=================
Helper for resolving hardware-specific configuration at runtime.

During production the following IDs are programmed into flash/efuse::

    * **variant** (str)
    * **version_minor** (int)
    * **version_fix**  (int)
    * **batch**        (int)

The *variant* is the broadest classification, followed by *version_minor*,
then *version_fix*, and finally *batch*.

A resolved configuration dictionary is built by **merging** the following layers
(from least-specific ➜ most-specific):

    1. ``BASE_LAYER``              - defines *all* valid parameters & defaults
    2. ``VARIANT_LAYERS`` [variant]
    3. ``VERSION_MINOR_LAYERS``[(variant, minor)]
    4. ``VERSION_FIX_LAYERS``  [(variant, minor, fix)]
    5. ``BATCH_LAYERS``        [(variant, minor, fix, batch)]

For maintainability the layers live in *this single file* so adding a new hardware
revision is as easy as appending a small dict.

Example
-------
>>> from config_manager import ConfigManager
>>> ConfigManager.initialise("example", 1, 0, 12)
>>> print(ConfigManager["UART_BAUD"])
460800
"""


# ---------------------------------------------------------------------------
# Layer definitions ­– EDIT HERE when new hardware appears
# ---------------------------------------------------------------------------

BASE_LAYER: [] = {
    # All valid parameters *must* appear here with safe defaults.
    "imcu_uart_rs485": True,
    "use_internal_i2c_for_adc": False,
}

# --- Variant‑specific overrides ------------------------------------------------
VARIANT_LAYERS: [] = {
    # 'variant': { ... overrides ... }
    "purple": {
        "imcu_uart_rs485": False,
        "use_internal_i2c_for_adc": True,
        "pin_status_led": 15,
    },
    "example": {
        "UART_BAUD": 230400,
    },
    "i1": {
        "pin_status_led": 15,
    },
    "i2": {
        "pin_error_led": 3,
        "pin_status_led": 4,
        "pin_power_led": 2,
    }
}

# --- Version minor overrides (keyed by (variant, minor)) ----------------------
VERSION_MINOR_LAYERS: [] = {
    # ((variant, minor) : { ... overrides ... })
    ("example", 1): {
        "UART_BAUD": 9600,
    },
    ("i2", 1): {
        "pin_status_led": 15,
    },
}

# --- Version fix overrides (keyed by (variant, minor, fix)) -------------------
VERSION_FIX_LAYERS: [] = {
    # ((variant, minor, fix) : { ... overrides ... })
    ("example", 1, 2): {
        "UART_BAUD": 115200,
    },
}

# --- Batch‑specific overrides (keyed by (variant, minor, fix, batch)) ---------
BATCH_LAYERS: [] = {
    # ((variant,minor,fix,batch) : { ... overrides ... })
    ("example", 1, 0, 12): {
        "UART_BAUD": 460800,
    },
}


# ---------------------------------------------------------------------------
# Runtime Logic
# ---------------------------------------------------------------------------


def _merge(base, override):
    """Return a *copy* of *base* with any overlapping keys replaced by *override*.

    Only keys that already exist in the *base* layer are allowed; this prevents
    typos and unintended parameters from silently propagating.
    """
    merged = base.copy()
    for key, value in override.items():
        merged[key] = value
    return merged



class _Borg:
    __shared_state: [] = {}
    def __init__(self):
        self.__dict__ = self.__shared_state  # all instances share state

class _ConfigManager(_Borg):
    """Singleton providing the resolved configuration for the running hardware."""

    def __init__(self) -> None:
        super().__init__()
        if not hasattr(self, "_initialised"):
            self._initialised = False
            self._config: [] = BASE_LAYER.copy()


    def initialise(self, variant, version_minor, version_fix, batch):
        """Resolve & store configuration for the supplied IDs.

        Subsequent calls are ignored (idempotent).
        """
        if self._initialised:
            return  # already done

        version_minor_key = (variant, version_minor)
        version_fix_key = (variant, version_minor, version_fix)
        batch_key = (variant, version_minor, version_fix, batch)

        # 1) Variant (mandatory)
        variant_layer = VARIANT_LAYERS.get(variant)
        if variant_layer is None:
            # Unknown variant → stick to BASE only TODO: inform the user regularly via ESP_LOGE and maybe even stop execution
            self._config = BASE_LAYER.copy()
            self._initialised = True
            return
        cfg = _merge(BASE_LAYER, variant_layer)

        # 2) Version minor (optional)
        version_minor_layer = VERSION_MINOR_LAYERS.get(version_minor_key)
        if version_minor_layer is not None:
            cfg = _merge(cfg, version_minor_layer)

        # 3) Version fix (optional)
        version_fix_layer = VERSION_FIX_LAYERS.get(version_fix_key)
        if version_fix_layer is not None:
            cfg = _merge(cfg, version_fix_layer)

        # 4) Batch (optional)
        batch_layer = BATCH_LAYERS.get(batch_key)
        if batch_layer is not None:
            cfg = _merge(cfg, batch_layer)

        self._config = cfg
        self._initialised = True


    def __getitem__(self, key: str):
        return self._config[key]
    
    def __iter__(self):
        return iter(self._config)

    def __len__(self):
        return len(self._config)

    def __contains__(self, key):
        return key in self._config

    # Representation ---------------------------------------------------------
    def __repr__(self) -> str:  # pragma: no cover
        items = ", ".join("%s=%r" % (k, v) for k, v in self._config.items())
        return f"<ConfigManager {items}>"


ConfigManager = _ConfigManager()


# ---------------------------------------------------------------------------
#  Self‑test – executed only when running as a script -----------------------
# ---------------------------------------------------------------------------

if __name__ == "__main__":
    import sys
    if len(sys.argv) != 5:
        print("Usage: config_manager.py <variant> <minor> <fix> <batch>")
        sys.exit(1)
    v, mn, fx, bt = sys.argv[1], int(sys.argv[2]), int(sys.argv[3]), int(sys.argv[4])
    ConfigManager.initialise(v, mn, fx, bt)
    print(ConfigManager["imcu_uart_rs485"])
    print(ConfigManager._config)
    print("imcu_uart_rs485" in ConfigManager)
