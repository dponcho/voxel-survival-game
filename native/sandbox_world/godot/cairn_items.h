#pragma once
#include "core/object/ref_counted.h"
#include "core/variant/typed_array.h"

// What there is to carry, to make and to break, for the game's scripts. The tables are in
// core/items.h and core/recipes.h. An item is a number: that of a block, or of a thing.
class CairnItems : public RefCounted {
    GDCLASS(CairnItems, RefCounted);

public:
    static constexpr int FIRST_THING = 4096; // As in core/items.h.

    // Everything that is no block, in the order of its number from FIRST_THING on. What can
    // be eaten says how much hunger it takes away, how many ticks that takes, and what is left.
    static Array list_things();
    // The block that one of these becomes when it is put somewhere, or 0 if it stays what it is.
    static int becomes(int item);
    // How long it takes to break a block with something in the hand, or -1 if it never
    // breaks. "slower" is 1 on firm ground.
    static double seconds_to_mine(int block, int held, int slower);
    static int wear_from(int block, int held);
    // All recipes in the order of the recipe book. "needs" says for each place in the
    // smallest grid, row by row, which items will do. An empty place needs nothing. "wants"
    // sums that up: a name for each ingredient, how many, and again which items will do.
    static Array list_recipes();
    // The number of the recipe for the items in a square grid, row by row, or -1.
    static int find_recipe(const PackedInt32Array &grid);
    static int smelts_into(int item);
    // For how many ticks one of these burns, of which there are 20 in a second.
    static int burns_for(int item);
    static int leaves_behind(int item);
    // How far the arm has recovered so many ticks after a blow with one of these, and how far a
    // bow is drawn after so many ticks, both from 0 to 1. What a hit wears out a shield.
    static double recovered(int item, double ticks);
    static double drawn(int ticks);
    static int shield_wear(double points);
    // What lies in a chest that nobody has opened yet, as 27 stacks.
    static Array fill_chest(int chest, int64_t seed, Vector3i cell);
    // What bone meal makes of a crop, and whether somebody who lands on tilled soil after falling
    // so far tramples it. Both are a matter of luck.
    static int feed(int crop);
    static bool tramples(int onto, double fallen);

protected:
    static void _bind_methods();
};
