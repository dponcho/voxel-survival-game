#include "../../native/sandbox_world/core/block_mesh.h"
#include "../../native/sandbox_world/core/building.h"
#include "../../native/sandbox_world/core/paths.h"
#include "../../native/sandbox_world/core/physics.h"
#include "../../native/sandbox_world/core/rays.h"
#include <array>
#include <cassert>
#include <cmath>
#include <cstring>
#include <iostream>
#include <map>
#include <set>
#include <string>
#include <vector>

using namespace cairn;
enum Side { W, E, N, S };
enum FaceOf { UP, DOWN, EAST, WEST, SOUTH, NORTH };

struct Site : Physics::Ground {
    std::map<std::array<int, 3>, uint16_t> blocks;
    uint16_t get(int x, int y, int z) override { const auto found = blocks.find({ x, y, z }); return found != blocks.end() ? found->second : uint16_t(y < 0 ? STONE : AIR); }
    bool set(int x, int y, int z, uint16_t block) override { blocks[{ x, y, z }] = block; return true; }
    auto getter() { return [this](int x, int y, int z) { return get(x, y, z); }; }
};

// Every thing has its forms together, and each knows what it is.
static void forms() {
    std::map<std::string, int> first;
    for (int b = 0; b < BLOCK_COUNT; ++b) {
        const uint16_t block = uint16_t(b);
        if (b >= FIRST_FORMS && !is_loot(block)) assert((first_form(block) == block) == (first.count(BLOCKS[b].name) == 0));
        first.emplace(BLOCKS[b].name, b);
        if (b < FIRST_FORMS) { assert(icon_of(block) == b); continue; }
        // Whoever breaks a chest full of finds has a chest in their hands, tilled soil is soil again, and nobody picks up a cage, a film or a plant that grows.
        const uint16_t kept = is_loot(block) ? uint16_t(CHEST_WEST) : shape_of(block) == Shape::TILLED ? uint16_t(SOIL) : is_cage(block) || is_pool(block) || shape_of(block) == Shape::CROP ? uint16_t(AIR) : first_form(block);
        assert(std::string(BLOCKS[first_form(block)].name) == BLOCKS[b].name && item_of(block) == kept);
        assert(icon_of(block) == icon_of(first_form(block)));
        if (opens(block)) assert(with_open(block, true) != with_open(block, false) && is_open(with_open(block, true)) && !is_open(with_open(block, false)) && side_of(with_open(block, true)) == side_of(block) && first_form(with_open(block, true)) == first_form(block));
        if (is_door(block)) assert(other_door_half(other_door_half(block)) == block && is_upper_door(block) != is_upper_door(other_door_half(block)) && is_open(block) == is_open(other_door_half(block)));
    }
    std::set<int> icons;
    for (int b = 0; b < BLOCK_COUNT; ++b) if (b < FIRST_FORMS || first_form(uint16_t(b)) == b) assert(icons.insert(icon_of(uint16_t(b))).second);
    assert(*icons.rbegin() == int(icons.size()) - 1); // Without gaps.
    for (const uint16_t host : HOSTS) assert(is_infested(infested(host)) && host_of(infested(host)) == host);
    assert(infested(SOIL) == SOIL && host_of(SOIL) == SOIL && !is_infested(CHISELED_STONE_BRICKS) && loot_of(STRONGHOLD_HALL_LOOT_EAST) == loot_of(MAP_MAKER_LOOT_WEST) + 1 && loot_side(END_CITY_LOOT_SOUTH) == S);
    assert(side_of(OAK_STAIRS_NORTH) == N && hangs_upside_down(OAK_STAIRS_HUNG_NORTH) && !hangs_upside_down(OAK_STAIRS_NORTH) && form_of(IRON_DOOR_UPPER_RIGHT_OPEN_SOUTH) == 31);
    assert(is_slab(OAK_SLAB) && is_both_slabs(OAK_SLAB_BOTH) && !is_slab(SCULK_SENSOR) && !is_slab(OAK_PLANKS) && !is_both_slabs(OAK_SLAB));
    assert(lies(OAK_WOOD_X) == 1 && lies(BASALT_Z) == 2 && lies(OAK_WOOD) == 0 && laid(OAK_WOOD, 1) == OAK_WOOD_X && laid(PURPUR_PILLAR, 2) == PURPUR_PILLAR_Z && laid(OAK_WOOD_X, 0) == OAK_WOOD && laid(STONE, 1) == STONE);
    assert(opens_by_hand(OAK_DOOR_LEFT_WEST) && opens_by_hand(WARPED_GATE_WEST) && !opens_by_hand(IRON_DOOR_LEFT_WEST) && !opens_by_hand(IRON_TRAPDOOR_WEST) && !opens_by_hand(STONE));
}

static uint16_t put(Site &s, uint16_t block, int face, double height, int facing, double x = 0.5, double z = 0.5) {
    const double at[3] = { x, height, z };
    return form_placed(s.getter(), 0, 0, 0, block, face, at, facing);
}
static void placing() {
    Site s;
    // The high side of stairs is the far one. Under a ceiling and at the upper half of a wall they hang upside down.
    assert(put(s, OAK_STAIRS_WEST, UP, 0, S) == OAK_STAIRS_NORTH && put(s, OAK_STAIRS_WEST, DOWN, 1, W) == OAK_STAIRS_HUNG_EAST);
    assert(put(s, OAK_STAIRS_WEST, NORTH, 0.7, N) == OAK_STAIRS_HUNG_SOUTH && put(s, OAK_STAIRS_WEST, NORTH, 0.3, N) == OAK_STAIRS_SOUTH);
    assert(put(s, OAK_SLAB, UP, 0, S) == OAK_SLAB && put(s, OAK_SLAB, DOWN, 1, S) == OAK_SLAB_HUNG && put(s, OAK_SLAB, EAST, 0.6, S) == OAK_SLAB_HUNG && put(s, OAK_SLAB, EAST, 0.4, S) == OAK_SLAB);
    // Two slabs of a kind fill the cell.
    s.set(0, 0, 0, OAK_SLAB_HUNG);
    assert(put(s, OAK_SLAB, UP, 0, S) == OAK_SLAB_BOTH && put(s, BIRCH_SLAB, UP, 0, S) == BIRCH_SLAB);
    assert(takes_in(OAK_SLAB, OAK_SLAB, UP, 0.5) && !takes_in(OAK_SLAB, OAK_SLAB, EAST, 0.4) && takes_in(OAK_SLAB_HUNG, OAK_SLAB, DOWN, 0.5) && !takes_in(OAK_SLAB_HUNG, OAK_SLAB, UP, 1));
    assert(!takes_in(OAK_SLAB, BIRCH_SLAB, UP, 0.5) && !takes_in(OAK_SLAB_BOTH, OAK_SLAB, UP, 1) && !takes_in(OAK_SLAB, OAK_PLANKS, UP, 0.5) && !takes_in(SCULK_SENSOR, OAK_SLAB, UP, 0.5));
    s.blocks.clear();
    // Trunks lie the way of the face that somebody aims at.
    assert(put(s, OAK_WOOD, UP, 0, S) == OAK_WOOD && put(s, OAK_WOOD, WEST, 0.5, E) == OAK_WOOD_X && put(s, QUARTZ_PILLAR, SOUTH, 0.5, S) == QUARTZ_PILLAR_Z && put(s, STONE, EAST, 0.5, E) == STONE);
    assert(put(s, OAK_GATE_WEST, UP, 0, S) == OAK_GATE_NORTH && put(s, OAK_FENCE, UP, 0, S) == OAK_FENCE && put(s, GLASS_PANE, EAST, 0.5, S) == GLASS_PANE);
    // Rods point away from what they are put on.
    assert(put(s, END_ROD_WEST, UP, 0, S) == END_ROD_UP && put(s, END_ROD_WEST, DOWN, 1, S) == END_ROD_DOWN && put(s, END_ROD_WEST, EAST, 0.5, E) == END_ROD_WEST && put(s, END_ROD_WEST, NORTH, 0.5, N) == END_ROD_SOUTH);
    // Trapdoors hang on the wall, or on the far side.
    assert(put(s, OAK_TRAPDOOR_WEST, EAST, 0.2, S) == OAK_TRAPDOOR_WEST && put(s, OAK_TRAPDOOR_WEST, NORTH, 0.8, N) == OAK_TRAPDOOR_HUNG_SOUTH && put(s, OAK_TRAPDOOR_WEST, UP, 0, S) == OAK_TRAPDOOR_NORTH && put(s, OAK_TRAPDOOR_WEST, DOWN, 1, W) == OAK_TRAPDOOR_HUNG_EAST);
    // Ladders lean on the wall before them, or on any there is.
    s.set(0, 0, 1, STONE);
    s.set(-1, 0, 0, STONE);
    assert(put(s, LADDER_WEST, NORTH, 0.5, N) == LADDER_SOUTH && put(s, LADDER_WEST, EAST, 0.5, E) == LADDER_WEST && put(s, LADDER_WEST, UP, 0, N) == LADDER_SOUTH && put(s, LADDER_WEST, UP, 0, S) == LADDER_WEST);
    s.set(0, 0, 1, OAK_STAIRS_NORTH); // Its high side carries one, the low one does not.
    assert(put(s, LADDER_WEST, NORTH, 0.5, N) == LADDER_SOUTH);
    s.set(0, 0, 1, OAK_STAIRS_SOUTH);
    assert(put(s, LADDER_WEST, NORTH, 0.5, N) == LADDER_WEST);
    s.blocks.clear();
    // A door stands on the side of whoever puts it there, with the hinge where they aim.
    assert(put(s, OAK_DOOR_LEFT_WEST, UP, 0, S, 0.8) == OAK_DOOR_RIGHT_SOUTH && put(s, OAK_DOOR_LEFT_WEST, UP, 0, S, 0.2) == OAK_DOOR_LEFT_SOUTH && put(s, OAK_DOOR_LEFT_WEST, UP, 0, N, 0.2) == OAK_DOOR_RIGHT_NORTH);
    assert(put(s, OAK_DOOR_LEFT_WEST, UP, 0, W, 0.5, 0.8) == OAK_DOOR_RIGHT_WEST && put(s, OAK_DOOR_LEFT_WEST, UP, 0, E, 0.5, 0.2) == OAK_DOOR_RIGHT_EAST);
    s.set(1, 0, 0, STONE); // It turns around at a wall,
    assert(put(s, OAK_DOOR_LEFT_WEST, UP, 0, S, 0.2) == OAK_DOOR_RIGHT_SOUTH && put(s, OAK_DOOR_LEFT_WEST, UP, 0, N, 0.2) == OAK_DOOR_LEFT_NORTH);
    s.set(1, 0, 0, OAK_DOOR_RIGHT_SOUTH); // and two of them open to both sides.
    assert(put(s, OAK_DOOR_LEFT_WEST, UP, 0, S, 0.8) == OAK_DOOR_LEFT_SOUTH && put(s, BIRCH_DOOR_LEFT_WEST, UP, 0, S, 0.8) == BIRCH_DOOR_RIGHT_SOUTH);
    s.set(1, 0, 0, AIR);
    s.set(-1, 0, 0, OAK_DOOR_LEFT_SOUTH);
    assert(put(s, OAK_DOOR_LEFT_WEST, UP, 0, S, 0.2) == OAK_DOOR_RIGHT_SOUTH);

    // A closed door stands on its side, and an open one at its hinge.
    assert(stands_at(OAK_DOOR_LEFT_SOUTH) == S && stands_at(OAK_DOOR_LEFT_OPEN_SOUTH) == W && stands_at(OAK_DOOR_RIGHT_OPEN_SOUTH) == E && stands_at(OAK_DOOR_RIGHT_OPEN_WEST) == S && stands_at(OAK_DOOR_LEFT_OPEN_WEST) == N);
    assert(turned_by(OAK_DOOR_LEFT_WEST, S) == OAK_DOOR_LEFT_OPEN_WEST && turned_by(OAK_DOOR_UPPER_RIGHT_OPEN_WEST, S) == OAK_DOOR_UPPER_RIGHT_WEST && turned_by(OAK_TRAPDOOR_HUNG_EAST, S) == OAK_TRAPDOOR_HUNG_OPEN_EAST);
    // Gates open away from whoever is there.
    assert(turned_by(OAK_GATE_NORTH, S) == OAK_GATE_OPEN_NORTH && turned_by(OAK_GATE_NORTH, N) == OAK_GATE_OPEN_SOUTH && turned_by(OAK_GATE_NORTH, W) == OAK_GATE_OPEN_NORTH && turned_by(OAK_GATE_OPEN_NORTH, N) == OAK_GATE_NORTH);
}

static double volume(Site &s, int x, int y, int z, bool tall = false) {
    Boxes boxes;
    boxes_of(s.getter(), x, y, z, s.get(x, y, z), tall, boxes);
    int filled = 0;
    constexpr int FINE = 32;
    for (int i = 0; i < FINE; ++i) for (int j = 0; j < 2 * FINE; ++j) for (int k = 0; k < FINE; ++k) for (int n = 0; n < boxes.count; ++n) {
        const Box &b = boxes.list[n];
        const double p[3] = { (i + 0.5) / FINE, (j + 0.5) / FINE, (k + 0.5) / FINE };
        if (p[0] > b.from[0] && p[0] < b.to[0] && p[1] > b.from[1] && p[1] < b.to[1] && p[2] > b.from[2] && p[2] < b.to[2]) { ++filled; break; }
    }
    return double(filled) / (FINE * FINE * FINE);
}
static void joining() {
    Site s;
    s.set(0, 0, 0, OAK_STAIRS_NORTH);
    assert(volume(s, 0, 0, 0) == 0.75);
    // Around an outer corner a quarter is left of the high half, and around an inner one three.
    s.set(0, 0, -1, OAK_STAIRS_WEST);
    assert(volume(s, 0, 0, 0) == 0.625 && quarters_of(s.getter(), 0, 0, 0, OAK_STAIRS_NORTH) == 0b0001);
    s.set(-1, 0, 0, OAK_STAIRS_NORTH);
    assert(volume(s, 0, 0, 0) == 0.625);
    s.set(1, 0, 0, OAK_STAIRS_NORTH); // One beside it that runs on where the corner would open keeps it straight.
    assert(volume(s, 0, 0, 0) == 0.75);
    s.blocks.clear();
    s.set(0, 0, 0, OAK_STAIRS_NORTH);
    s.set(0, 0, 1, OAK_STAIRS_WEST);
    assert(volume(s, 0, 0, 0) == 0.875 && quarters_of(s.getter(), 0, 0, 0, OAK_STAIRS_NORTH) == 0b0111);
    s.set(0, 0, 1, OAK_STAIRS_HUNG_WEST); // Upside down does not join right way up.
    assert(volume(s, 0, 0, 0) == 0.75);
    // Fences join each other, solid blocks and gates across their way, but not bricks, glass panes or leaves.
    s.blocks.clear();
    s.set(0, 0, 0, OAK_FENCE);
    const auto arms = [&](uint16_t beside, uint16_t here = OAK_FENCE) { s.set(1, 0, 0, beside); return arms_of(s.getter(), 0, 0, 0, here) == 0b0010; };
    assert(arms(OAK_FENCE) && arms(BIRCH_FENCE) && arms(STONE) && arms(GLASS) && arms(OAK_SLAB_BOTH) && arms(OAK_GATE_NORTH) && arms(OAK_STAIRS_WEST));
    assert(!arms(NETHER_BRICK_FENCE) && !arms(OAK_LEAVES) && !arms(GLASS_PANE) && !arms(COBBLE_WALL) && !arms(OAK_GATE_WEST) && !arms(OAK_SLAB) && !arms(OAK_STAIRS_EAST) && !arms(PUMPKIN) && !arms(AIR) && !arms(OAK_DOOR_LEFT_WEST));
    assert(arms(COBBLE_WALL, STONE_BRICK_WALL) && arms(GLASS_PANE, COBBLE_WALL) && arms(COBBLE_WALL, IRON_BARS) && arms(GLASS_PANE, IRON_BARS) && !arms(OAK_FENCE, COBBLE_WALL) && arms(OAK_GATE_NORTH, COBBLE_WALL) && !arms(OAK_GATE_NORTH, GLASS_PANE) && arms(NETHER_BRICK_FENCE, NETHER_BRICK_FENCE));
    // Straight walls have no posts, unless something stands on them.
    s.blocks.clear();
    for (int x = -1; x <= 1; ++x) s.set(x, 0, 0, COBBLE_WALL);
    const auto post = [&](int x) { return has_post(s.getter(), x, 0, 0, arms_of(s.getter(), x, 0, 0, COBBLE_WALL)); };
    assert(!post(0) && post(1) && post(-1));
    s.set(0, 1, 0, COBBLE_WALL);
    assert(post(0));
    s.set(0, 1, 0, TORCH);
    assert(post(0));
    s.set(0, 1, 0, AIR);
    s.set(0, 0, 1, COBBLE_WALL);
    assert(post(0));
    // Fences are half a block higher for whoever bumps into them.
    s.blocks.clear();
    s.set(0, 0, 0, OAK_FENCE);
    assert(volume(s, 0, 0, 0) == 0.0625 && volume(s, 0, 0, 0, true) == 0.09375);
}

// A body of the player's size walks east, in steps of a tick, while it falls.
static std::array<double, 2> walk_east(Site &s, double x, double y, int ticks) {
    double falls = 0;
    bool grounded = true;
    for (int t = 0; t < ticks; ++t) {
        falls -= 0.08;
        const Box body{ { x - 0.3, y, 0.2 }, { x + 0.3, y + 1.8, 0.8 } };
        double way[3] = { 0.2, falls, 0 };
        slide_and_step(s.getter(), body, way, grounded);
        grounded = way[1] > falls + 1e-9;
        if (grounded) falls = 0;
        x += way[0];
        y += way[1];
        // Nobody ends inside of anything.
        const Box now{ { x - 0.3 + 1e-6, y + 1e-6, 0.2 + 1e-6 }, { x + 0.3 - 1e-6, y + 1.8 - 1e-6, 0.8 - 1e-6 } };
        for (int i = int(std::floor(now.from[0])); i <= int(std::floor(now.to[0])); ++i) for (int j = int(std::floor(now.from[1])) - 1; j <= int(std::floor(now.to[1])); ++j) {
            if (!is_solid(s.get(i, j, 0))) continue;
            Boxes boxes;
            boxes_of(s.getter(), i, j, 0, s.get(i, j, 0), true, boxes);
            for (int n = 0; n < boxes.count; ++n) {
                const Box &b = boxes.list[n];
                assert(now.to[0] <= b.from[0] + i || now.from[0] >= b.to[0] + i || now.to[1] <= b.from[1] + j || now.from[1] >= b.to[1] + j || now.to[2] <= b.from[2] || now.from[2] >= b.to[2]);
            }
        }
    }
    return { x, y };
}
static void walking() {
    Site s;
    // Through a door whose lintel is right above the head, from a trodden path onto the floor behind it.
    for (int x = -3; x <= 6; ++x) s.set(x, 0, 0, x < 2 ? uint16_t(TRODDEN_PATH) : uint16_t(OAK_PLANKS));
    s.set(2, 3, 0, OAK_PLANKS);
    assert(walk_east(s, 0, 0.9375, 20)[0] > 3.5);
    s.set(2, 3, 0, AIR);
    s.set(1, 3, 0, OAK_PLANKS); // Right above the head already.
    assert(walk_east(s, 0, 0.9375, 20)[0] > 3.5);
    s.set(2, 2, 0, OAK_PLANKS); // Only one block high.
    assert(walk_east(s, 0, 0.9375, 20)[0] < 1.71);
    s.blocks.clear();
    // Up and over a flight of stairs and half blocks without a jump.
    for (int n = 0; n < 4; ++n) for (int y = 0; y <= n; ++y) s.set(2 + n, y, 0, y == n ? OAK_STAIRS_EAST : STONE);
    auto [x, y] = walk_east(s, 0, 0, 24);
    assert(x > 4 && std::abs(y - 4) < 1.01);
    s.blocks.clear();
    s.set(2, 0, 0, OAK_SLAB);
    s.set(3, 0, 0, OAK_SLAB_BOTH);
    auto over = walk_east(s, 0, 0, 14);
    assert(over[0] > 2.7 && std::abs(over[1] - 1) < 1e-9);
    // A whole block stops them, and so do fences, walls, closed gates and doors, however they stand.
    const auto stops_at = [&](uint16_t block, double least, double most) {
        s.blocks.clear();
        s.set(3, 0, 0, block);
        s.set(3, 1, 0, is_door(block) ? other_door_half(block) : uint16_t(AIR));
        s.set(3, 0, 1, OAK_FENCE);
        s.set(3, 0, -1, OAK_FENCE);
        const auto [far, up] = walk_east(s, 1, 0, 40);
        return far + 0.3 >= least - 1e-6 && far + 0.3 <= most + 1e-6 && (std::abs(up) < 1e-9 || most > 5);
    };
    assert(stops_at(STONE, 3, 3) && stops_at(OAK_FENCE, 3.375, 3.375) && stops_at(COBBLE_WALL, 3.25, 3.25) && stops_at(IRON_BARS, 3.4375, 3.4375) && stops_at(OAK_GATE_WEST, 3.375, 3.375) && stops_at(OAK_DOOR_LEFT_WEST, 3, 3) && stops_at(OAK_DOOR_LEFT_EAST, 3.8125, 3.8125));
    assert(stops_at(OAK_GATE_OPEN_WEST, 6, 99) && stops_at(OAK_DOOR_LEFT_OPEN_WEST, 6, 99) && stops_at(OAK_TRAPDOOR_WEST, 6, 99) && stops_at(OAK_SLAB, 6, 99) && stops_at(OAK_STAIRS_EAST, 6, 99) && stops_at(OAK_STAIRS_WEST, 3, 3) && stops_at(OAK_STAIRS_HUNG_WEST, 3, 3) && stops_at(OAK_STAIRS_HUNG_EAST, 3, 3.5));
    // Nobody jumps over a fence: it is one and a half blocks high.
    s.blocks.clear();
    s.set(1, 0, 0, OAK_FENCE);
    const Box body{ { 0.2, 1.25, 0.2 }, { 0.8, 3.05, 0.8 } };
    double way[3] = { 1, 0, 0 };
    slide(s.getter(), body, way);
    assert(std::abs(way[0] - 0.575) < 1e-9);
    // With a margin a body keeps its distance, and does not get stuck if it is a little too deep.
    s.set(1, 0, 0, STONE);
    s.set(1, 1, 0, STONE);
    const Box deep{ { 0.402, -0.0005, 0.2 }, { 1.002, 1.8, 0.8 } };
    double along[3] = { 0.3, -0.1, 0.25 };
    slide(s.getter(), deep, along, { 0.001, 0.005 });
    assert(along[0] == 0 && along[1] == 0 && along[2] == 0.25);
}

static Meeting aim(Site &s, double x, double y, double z, double wx, double wy, double wz) {
    const double from[3] = { x, y, z }, way[3] = { wx, wy, wz };
    return aimed_at(s.getter(), from, way);
}
static void aiming() {
    Site s;
    s.set(5, 0, 0, OAK_STAIRS_EAST);
    Meeting m = aim(s, 0, 0.25, 0.5, 10, 0, 0); // The low half, and over it the step.
    assert(m.happens() && m.block == OAK_STAIRS_EAST && std::abs(m.share - 0.5) < 1e-9 && m.side == 1);
    m = aim(s, 0, 0.75, 0.5, 10, 0, 0);
    assert(m.happens() && std::abs(m.share - 0.55) < 1e-9);
    m = aim(s, 5.25, 3, 0.5, 0, -10, 0);
    assert(m.happens() && std::abs(m.share - 0.25) < 1e-9 && m.side == 2);
    // Between the posts and rails of a fence one sees what lies behind.
    s.set(5, 0, 0, OAK_FENCE);
    s.set(6, 0, 0, STONE);
    s.set(6, 0, 1, STONE);
    m = aim(s, 0, 0.5, 0.1, 10, 0, 0);
    assert(m.block == STONE && m.cell[0] == 6 && m.side == 1);
    m = aim(s, 0, 0.5, 0.5, 10, 0, 0);
    assert(m.block == OAK_FENCE && std::abs(m.share - 0.5375) < 1e-9);
    // Grass can be aimed at, water cannot, and whoever is inside of a block has it before them.
    s.set(3, 0, 0, GRASS);
    s.set(2, 0, 0, WATER_TOP);
    m = aim(s, 0, 0.5, 0.5, 10, 0, 0);
    assert(m.block == GRASS);
    const double from[3] = { 0, 0.5, 0.5 }, way[3] = { 10, 0, 0 };
    assert(first_solid(s.getter(), from, way).block == OAK_FENCE);
    m = aim(s, 6.5, 0.5, 0.3, 0.1, 0, 3);
    assert(m.block == STONE && m.share == 0 && m.side == 5 && m.cell[0] == 6);
    // The outline of a cube has twelve edges, and stairs have none where their halves lie on each other.
    const auto count = [&](uint16_t block) {
        s.blocks.clear();
        s.set(0, 0, 0, block);
        Boxes boxes;
        boxes_of(s.getter(), 0, 0, 0, block, false, boxes);
        int edges = 0;
        double sum = 0;
        edges_of(boxes, [&](const double (&a)[3], const double (&b)[3]) { ++edges; sum += std::abs(a[0] - b[0]) + std::abs(a[1] - b[1]) + std::abs(a[2] - b[2]); });
        return std::pair(edges, sum);
    };
    assert(count(STONE) == std::pair(12, 12.0) && count(OAK_SLAB) == std::pair(12, 10.0) && count(OAK_STAIRS_NORTH) == std::pair(18, 14.0));
}

static void holding() {
    Site s;
    Physics physics(false);
    const auto held = [&](int x, int y, int z) { return Physics::is_held(s, x, y, z, s.get(x, y, z)); };
    s.set(0, 0, 0, OAK_DOOR_LEFT_WEST);
    assert(!held(0, 0, 0));
    s.set(0, 1, 0, OAK_DOOR_UPPER_LEFT_WEST);
    assert(held(0, 0, 0) && held(0, 1, 0));
    // Without ground both halves come loose, and one door falls out.
    s.set(0, -1, 0, AIR);
    physics.notice(s, 0, -1, 0);
    for (int t = 0; t < 10; ++t) { physics.tick(s); physics.work(s, 100); }
    assert(s.get(0, 0, 0) == AIR && s.get(0, 1, 0) == AIR && physics.loose.size() == 2);
    // Torches stand on fences, walls and the full sides of slabs and stairs, and nowhere else.
    const auto carries = [&](uint16_t block) { s.set(0, 0, 0, block); s.set(0, 1, 0, TORCH); return held(0, 1, 0); };
    for (const uint16_t block : { STONE, OAK_FENCE, COBBLE_WALL, OAK_SLAB_HUNG, OAK_SLAB_BOTH, OAK_STAIRS_HUNG_EAST, GLASS_PANE, OAK_GATE_NORTH, OAK_TRAPDOOR_HUNG_WEST, OAK_WOOD_X, GLASS }) assert(carries(block));
    for (const uint16_t block : { OAK_SLAB, OAK_STAIRS_EAST, OAK_TRAPDOOR_WEST, OAK_TRAPDOOR_HUNG_OPEN_WEST, OAK_GATE_OPEN_NORTH, OAK_DOOR_UPPER_LEFT_WEST, LADDER_WEST, SCULK_SENSOR }) assert(!carries(block));
    // Sand breaks on what is lower than its cell, and lies on what is not.
    const auto falls_on = [&](uint16_t block) {
        s.blocks.clear();
        physics.loose.clear();
        s.set(0, 0, 0, block);
        s.set(0, 4, 0, SAND);
        physics.notice(s, 0, 4, 0);
        for (int t = 0; t < 60; ++t) { physics.tick(s); physics.work(s, 100); }
        return s.get(0, 1, 0) == SAND ? 1 : physics.loose.size() == 1 ? 0 : -1;
    };
    assert(falls_on(STONE) == 1 && falls_on(OAK_STAIRS_EAST) == 1 && falls_on(OAK_FENCE) == 1 && falls_on(OAK_SLAB) == 0 && falls_on(OAK_TRAPDOOR_WEST) == 0 && falls_on(OAK_SLAB_HUNG) == 1);
    // Water does not get into any of them.
    for (const uint16_t block : { OAK_DOOR_LEFT_WEST, OAK_GATE_OPEN_NORTH, LADDER_WEST, OAK_FENCE, OAK_SLAB, OAK_TRAPDOOR_OPEN_WEST }) {
        s.blocks.clear();
        for (int z = -1; z <= 1; ++z) for (int y = 0; y < 2; ++y) if (z != 0) for (int x = 0; x < 3; ++x) s.set(x, y, z, STONE);
        s.set(3, 0, 0, STONE); // So that the ladder and the door have something to hold on to.
        s.set(1, 0, 0, block);
        if (is_door(block)) s.set(1, 1, 0, other_door_half(block));
        if (block == LADDER_WEST) s.set(1, 0, 0, LADDER_NORTH);
        s.set(0, 0, 0, WATER_TOP);
        physics.notice(s, 0, 0, 0);
        for (int t = 0; t < 60; ++t) { physics.tick(s); physics.work(s, 100); }
        assert(!is_water(s.get(1, 0, 0)) && !is_water(s.get(2, 0, 0)));
    }
    // Creatures find their way over slabs and stairs and through open doors, but not through closed ones or over fences.
    Paths paths;
    const auto gets_through = [&](uint16_t block) {
        s.blocks.clear();
        for (int z = -3; z <= 3; ++z) for (int y = 0; y < 3; ++y) if (z != 0 || y == 2) s.set(3, y, z, STONE);
        for (int x = -3; x <= 9; ++x) for (int y = 0; y < 3; ++y) { s.set(x, y, -3, STONE); s.set(x, y, 3, STONE); }
        for (int z = -3; z <= 3; ++z) for (int y = 0; y < 3; ++y) { s.set(-3, y, z, STONE); s.set(9, y, z, STONE); }
        s.set(3, 0, 0, block);
        if (is_door(block)) s.set(3, 1, 0, other_door_half(block));
        std::vector<Paths::Cell> way;
        int looks = 0;
        return paths.find(s, { 1, 2, 3 }, { 0, 0, 0 }, { 6, 0, 0 }, 0, 600, way, looks);
    };
    assert(gets_through(AIR) && gets_through(OAK_DOOR_LEFT_OPEN_WEST) && gets_through(OAK_GATE_OPEN_WEST) && gets_through(LADDER_NORTH));
    assert(!gets_through(OAK_DOOR_LEFT_WEST) && !gets_through(OAK_GATE_WEST) && !gets_through(OAK_FENCE) && !gets_through(IRON_BARS) && !gets_through(COBBLE_WALL));
}

// Every form can be drawn, and what one sees of it lies on what one bumps into.
static void drawing() {
    std::vector<uint16_t> blocks(REGION_CELLS, AIR);
    const std::vector<uint8_t> light(REGION_CELLS, 15 << 4);
    const Surroundings plain;
    const auto at = [&](int x, int y, int z) -> uint16_t & { return blocks[size_t(detail::step_to(x, y, z))]; };
    const auto get = [&](int x, int y, int z) { return at(x, y, z); };
    for (int b = FIRST_FORMS; b < BLOCK_COUNT; ++b) for (const uint16_t beside : { uint16_t(AIR), uint16_t(b), uint16_t(STONE) }) {
        at(5, 5, 5) = uint16_t(b);
        at(6, 5, 5) = at(5, 5, 6) = beside;
        Boxes boxes;
        boxes_of(get, 5, 5, 5, uint16_t(b), false, boxes);
        double low[3] = { 9, 9, 9 }, high[3] = { -9, -9, -9 };
        for (int n = 0; n < boxes.count; ++n) for (int a = 0; a < 3; ++a) { low[a] = std::min(low[a], boxes.list[n].from[a] + 4); high[a] = std::max(high[a], boxes.list[n].to[a] + 4); }
        int faces = 0;
        mesh_region(blocks.data(), light.data(), plain, 7, [&](Material material, const FaceCorner (&c)[4]) {
            ++faces;
            assert(material == (is_pool(uint16_t(b)) ? GATEWAY : CUTOUT) || (material == SOLID && !is_pool(uint16_t(b))));
            for (const FaceCorner &corner : c) {
                // Gates hang a little lower between walls, and the wings of open ones reach out of what one bumps into.
                // Plants are drawn as whole pictures, of which only the lower part is there to aim at, and a chest has a latch.
                if (is_sapling(uint16_t(b))) {
                    assert(corner.x >= 4 && corner.x <= 5 && corner.y >= 4 && corner.y <= 5 && corner.z >= 4 && corner.z <= 5);
                } else if (const Shape shape = shape_of(uint16_t(b)); shape != Shape::FENCE_GATE && shape != Shape::CROP && shape != Shape::CHEST) assert(corner.x > low[0] - 1e-5 && corner.x < high[0] + 1e-5 && corner.y > low[1] - 1e-5 && corner.y < high[1] + 1e-5 && corner.z > low[2] - 1e-5 && corner.z < high[2] + 1e-5);
                const double v = corner.v - 64 * std::floor(corner.v / 64);
                assert(is_pool(uint16_t(b)) || (corner.u >= 0 && corner.u <= 1 && v >= 0 && v <= 1)); // Pools go on from block to block.
            }
        }, detail::step_to(5, 5, 5));
        assert(faces > 0 && faces < 80);
        at(5, 5, 5) = at(6, 5, 5) = at(5, 5, 6) = AIR;
    }
    // Stone hides the face that lies on it, half blocks hide what lies on them, and panes the edge between them.
    const auto count = [&](uint16_t one, uint16_t other, int x, int y, int z) {
        at(5, 5, 5) = one;
        at(5 + x, 5 + y, 5 + z) = other;
        const int faces = count_faces(blocks.data());
        at(5, 5, 5) = at(5 + x, 5 + y, 5 + z) = AIR;
        return faces;
    };
    assert(count(STONE, OAK_SLAB, 0, 1, 0) == 10 && count(OAK_SLAB, STONE, 0, 1, 0) == 12 && count(OAK_SLAB_HUNG, STONE, 0, 1, 0) == 10 && count(OAK_SLAB, OAK_SLAB, 1, 0, 0) == 10 && count(OAK_SLAB, OAK_SLAB_HUNG, 0, -1, 0) == 10);
    assert(count(STONE, OAK_WOOD_X, 1, 0, 0) == 10 && count(GLASS_PANE, AIR, 0, 1, 0) == 6 && count(OAK_DOOR_LEFT_WEST, OAK_DOOR_UPPER_LEFT_WEST, 0, 1, 0) == 10);
}

int main() {
    forms();
    placing();
    joining();
    walking();
    aiming();
    holding();
    drawing();
    std::cout << "Houses can be built" << std::endl;
}
