# Include the rp2 board defaults
include("$(PORT_DIR)/boards/manifest.py")

# Pull from micropython-lib during build
require("copy")