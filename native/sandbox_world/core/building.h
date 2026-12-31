#pragma once
#include "touch.h"

namespace cairn {
// How somebody puts down what houses are built from, and what happens when they open it: which
// way stairs lead, which half of its cell a slab takes, where a door has its hinge. All of it
// by the rules of Java Edition.
//
// "face" is the side of the block they aimed at, with the new one before it: up, down, east,
// west, south and north, as for the faces of a block. "height" says how far up in the cell the
// point was that they aimed at, from 0 to 1. "facing" is the side of the cell that looks
// towards them, counted as in clings_to().

// Whether a slab takes in another one of its kind, so that both fill the cell: if somebody
// aims at the inner side of it, or at it past its edge.
constexpr bool takes_in(uint16_t there, uint16_t slab, int face, double height) {
    if (slab == SNOW_COVER && snow_layers(there)) return face == 0 && there != SNOW_8;
    if (!is_slab(slab) || first_form(there) != first_form(slab) || is_both_slabs(there)) return false;
    const bool upper = shape_of(there) == Shape::UPPER_SLAB;
    return face < 2 ? face == int(upper) : (height > 0.5) != upper;
}
// The side of the cell where the block is that they aimed at, or -1 if it lies above or below.
constexpr int side_behind(int face) { return face - 2 < 0 ? -1 : face - 2; }

// Doors turn away from what is solid beside them, and two beside each other open to both
// sides. Otherwise the hinge is on the side of the door that somebody aimed at.
template <class Get>
bool has_hinge_on_the_right(const Get &get, int x, int y, int z, uint16_t door, int facing, double at_x, double at_z) {
    const int right = side_to_the_right(facing), left = right ^ 1;
    const auto beside = [&](int side, int up) { return uint16_t(get(x + SIDE_WAYS[side][0], y + up, z + SIDE_WAYS[side][1])); };
    const auto is_firm = [&](int side, int up) { const uint16_t b = beside(side, up); return int(b < BLOCK_COUNT && is_cube(b)); };
    const auto is_same = [&](int side) { const uint16_t b = beside(side, 0); return is_door(b) && first_form(b) == first_form(door) && !is_upper_door(b); };
    const int leans = is_firm(right, 0) + is_firm(right, 1) - is_firm(left, 0) - is_firm(left, 1);
    if ((is_same(left) && !is_same(right)) || leans > 0) return true;
    if ((is_same(right) && !is_same(left)) || leans < 0) return false;
    const double along = facing < 2 ? at_z : at_x; // How far from the west or from the north.
    return right & 1 ? along > 0.5 : along < 0.5;
}

// The form that a block takes there. Of a door it is the lower half.
template <class Get>
uint16_t form_placed(const Get &get, int x, int y, int z, uint16_t block, int face, const double (&at)[3], int facing) {
    if (block == SNOW_COVER) {
        const int depth = snow_layers(get(x, y, z));
        return depth < 8 ? layer_of_snow(depth + 1) : block;
    }
    if (is_kept(block) || is_sapling(block)) return block;
    const uint16_t first = first_form(block);
    const bool in_upper_half = face == 1 || (face > 1 && at[1] > 0.5);
    switch (shape_of(first)) {
        case Shape::SLAB:
            if (!is_slab(first)) return block;
            if (const uint16_t there = get(x, y, z); first_form(there) == first && !is_both_slabs(there)) return uint16_t(first + 2);
            return uint16_t(first + int(in_upper_half));
        case Shape::STAIRS: return uint16_t(first + (facing ^ 1) + (in_upper_half ? 4 : 0)); // Their high side is the far one.
        case Shape::FENCE_GATE: return uint16_t(first + (facing ^ 1));
        case Shape::DOOR: return uint16_t(first + facing + (has_hinge_on_the_right(get, x, y, z, first, facing, at[0], at[2]) ? 4 : 0));
        case Shape::TRAPDOOR: return uint16_t(first + (side_behind(face) >= 0 ? side_behind(face) : facing ^ 1) + (in_upper_half ? 8 : 0));
        case Shape::LADDER: {
            const auto leans = [&](int side) { const uint16_t wall = get(x + SIDE_WAYS[side][0], y, z + SIDE_WAYS[side][1]); return wall < BLOCK_COUNT && bears(wall, 2 + (side ^ 1)); };
            for (const int side : { side_behind(face), facing ^ 1, 0, 1, 2, 3 }) if (side >= 0 && leans(side)) return uint16_t(first + side);
            return first;
        }
        case Shape::LANTERN: {
            const auto holds = [&](int up) { const uint16_t b = get(x, y + up, z); return b < BLOCK_COUNT && bears(b, up > 0 ? 1 : 0); };
            return (face == 1 && holds(1)) || !holds(-1) ? hangs_as(first) : first;
        }
        // It points away from what it is put on.
        case Shape::ROD: return uint16_t(first + (face < 2 ? 4 + face : side_behind(face)));
        default: return face < 2 ? first : laid(first, face < 4 ? 1 : 2);
    }
}

// What becomes of a door, a trapdoor or a gate that somebody opens or shuts by hand. A gate
// opens away from them.
constexpr uint16_t turned_by(uint16_t block, int facing) {
    if (!opens(block)) return block;
    uint16_t other = with_open(block, !is_open(block));
    if (shape_of(block) == Shape::FENCE_GATE && is_open(other) && (side_of(block) < 2) == (facing < 2)) other = uint16_t(other - side_of(other) + (facing ^ 1));
    return other;
}
} // namespace cairn
