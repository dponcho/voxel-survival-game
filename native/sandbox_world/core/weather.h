#pragma once
#include "biomes.h"

namespace cairn {
// Same storm, different precipitation in each climate. The two other
// dimensions never call this: they have no sky open to the weather.
enum Precipitation { DRY, RAIN, SNOWFALL };
constexpr Precipitation precipitation(int biome) {
    switch (biome) {
        case DESERT: case BADLANDS: case ERODED_BADLANDS: case WOODED_BADLANDS:
        case SAVANNA: case SAVANNA_PLATEAU: case WINDSWEPT_SAVANNA: return DRY;
        case SNOWY_PLAINS: case SNOWY_TAIGA: case SNOWY_BEACH: case FROZEN_OCEAN: case DEEP_FROZEN_OCEAN:
        case FROZEN_RIVER: case ICE_SPIKES: case GROVE: case SNOWY_SLOPES: case FROZEN_PEAKS: case JAGGED_PEAKS: return SNOWFALL;
        default: return RAIN;
    }
}
} // namespace cairn
