#include "config_catalog.h"
#include "board_config.h"
#include "variants/example/general.h"
#include "variants/example/v1_3/general.h"
#include "variants/example/v1_3/batch_1.h"
#include "variants/m1/general.h"
#include "variants/m2/general.h"
#include "variants/m2/v1_0/general.h"
#include "variants/m2/v2_0/general.h"
#include "variants/m3/general.h"
#include "variants/purple/general.h"

const LayerMeta LAYER_TABLE[] = {
    { "example", ANY32, ANY32, ANY32, &LAYER_EXAMPLE },
    { "example", 1, 3, ANY32, &LAYER_EXAMPLE_V1_3 },
    { "example", 1, 3, 1, &LAYER_EXAMPLE_V1_3_BATCH1 },
    { "m1", ANY32, ANY32, ANY32, &LAYER_M1 },
    { "m2", ANY32, ANY32, ANY32, &LAYER_M2 },
    { "m2", 1, 0, ANY32, &LAYER_M2_V1_0 },
    { "m2", 2, 0, ANY32, &LAYER_M2_V2_0 },
    { "m3", ANY32, ANY32, ANY32, &LAYER_M3 },
    { "purple", ANY32, ANY32, ANY32, &LAYER_PURPLE },
};
const size_t LAYER_TABLE_LEN = sizeof(LAYER_TABLE)/sizeof(LAYER_TABLE[0]);
