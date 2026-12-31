#pragma once
#include "items.h"

namespace cairn {
// A villager's coat determines their trade, including in villages saved
// before there were trades. Prices are for one exchange.
struct Offer { uint16_t takes; int cost; uint16_t gives; int amount, limit; };
struct PriceList { const char *name; Offer offers[4]; };
inline constexpr PriceList PRICE_LISTS[] = {
    { "Farmer", { { WHEAT, 20, EMERALD, 1, 16 }, { CARROT, 22, EMERALD, 1, 16 }, { EMERALD, 1, BREAD, 6, 16 }, { EMERALD, 1, APPLE, 4, 16 } } },
    { "Fletcher", { { STICK, 32, EMERALD, 1, 16 }, { FEATHER, 24, EMERALD, 1, 16 }, { EMERALD, 1, ARROW, 16, 12 }, { EMERALD, 2, A_BOW, 1, 4 } } },
    { "Smith", { { COAL, 15, EMERALD, 1, 16 }, { IRON_INGOT, 4, EMERALD, 1, 12 }, { EMERALD, 3, IRON_AXE, 1, 4 }, { EMERALD, 4, IRON_PICKAXE, 1, 4 } } },
    { "Butcher", { { RAW_CHICKEN, 14, EMERALD, 1, 16 }, { RAW_PORK, 7, EMERALD, 1, 16 }, { EMERALD, 1, COOKED_PORK, 5, 16 }, { EMERALD, 1, COOKED_CHICKEN, 8, 16 } } },
    { "Librarian", { { PAPER, 24, EMERALD, 1, 16 }, { BOOK, 4, EMERALD, 1, 12 }, { EMERALD, 1, LANTERN, 1, 12 }, { EMERALD, 6, BOOKSHELF, 1, 12 } } },
    { "Shepherd", { { WHITE_WOOL, 18, EMERALD, 1, 16 }, { BLACK_WOOL, 18, EMERALD, 1, 16 }, { EMERALD, 2, SHEARS, 1, 12 }, { EMERALD, 1, WHITE_WOOL, 1, 16 } } }
};
struct Stock {
    static constexpr int KINDS = sizeof(PRICE_LISTS) / sizeof(PriceList), OFFERS = 4, REFILL = 6000;
    int sold[OFFERS]{};
    int left = 0;
    static const PriceList &trade(uint8_t colour) { return PRICE_LISTS[colour % KINDS]; }
    bool take(uint8_t colour, int index) {
        if (index < 0 || index >= OFFERS || sold[index] >= trade(colour).offers[index].limit) return false;
        ++sold[index];
        if (left == 0) left = REFILL;
        return true;
    }
    void work() { if (left > 0 && --left == 0) for (int &n : sold) n = 0; }
};
} // namespace cairn
