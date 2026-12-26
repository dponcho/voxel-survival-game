#include "cairn_items.h"
#include "../core/combat.h"
#include "../core/growing.h"
#include "../core/loot.h"
#include "../core/recipes.h"
#include "../core/survival.h"
#include "core/object/class_db.h"
#include <algorithm>
#include <vector>

static_assert(CairnItems::FIRST_THING == cairn::FIRST_THING);

void CairnItems::_bind_methods() {
    ClassDB::bind_static_method("CairnItems", D_METHOD("list_things"), &CairnItems::list_things);
    ClassDB::bind_static_method("CairnItems", D_METHOD("becomes", "item"), &CairnItems::becomes);
    ClassDB::bind_static_method("CairnItems", D_METHOD("seconds_to_mine", "block", "held", "slower"), &CairnItems::seconds_to_mine);
    ClassDB::bind_static_method("CairnItems", D_METHOD("wear_from", "block", "held"), &CairnItems::wear_from);
    ClassDB::bind_static_method("CairnItems", D_METHOD("list_recipes"), &CairnItems::list_recipes);
    ClassDB::bind_static_method("CairnItems", D_METHOD("find_recipe", "grid"), &CairnItems::find_recipe);
    ClassDB::bind_static_method("CairnItems", D_METHOD("smelts_into", "item"), &CairnItems::smelts_into);
    ClassDB::bind_static_method("CairnItems", D_METHOD("burns_for", "item"), &CairnItems::burns_for);
    ClassDB::bind_static_method("CairnItems", D_METHOD("leaves_behind", "item"), &CairnItems::leaves_behind);
    ClassDB::bind_static_method("CairnItems", D_METHOD("recovered", "item", "ticks"), &CairnItems::recovered);
    ClassDB::bind_static_method("CairnItems", D_METHOD("drawn", "ticks"), &CairnItems::drawn);
    ClassDB::bind_static_method("CairnItems", D_METHOD("shield_wear", "points"), &CairnItems::shield_wear);
    ClassDB::bind_static_method("CairnItems", D_METHOD("fill_chest", "chest", "seed", "cell"), &CairnItems::fill_chest);
    ClassDB::bind_static_method("CairnItems", D_METHOD("feed", "crop"), &CairnItems::feed);
    ClassDB::bind_static_method("CairnItems", D_METHOD("tramples", "onto", "fallen"), &CairnItems::tramples);
    BIND_CONSTANT(FIRST_THING);
}

Array CairnItems::list_things() {
    Array result;
    for (int n = 0; n < cairn::THING_COUNT; ++n) {
        const uint16_t item = uint16_t(cairn::FIRST_THING + n);
        Dictionary d;
        d["name"] = cairn::THINGS[n].name;
        d["stack"] = cairn::stack_size(item);
        d["uses"] = cairn::uses_of(item);
        // What a blow with it costs, how many there can be in a second, and what one wears out.
        const cairn::Weapon weapon = cairn::weapon_of(item);
        d["points"] = weapon.points;
        d["a_second"] = weapon.a_second;
        d["blow_wear"] = weapon.wear;
        d["is_weapon"] = cairn::tool_of(item) >= cairn::Tool::PICKAXE && cairn::tool_of(item) <= cairn::Tool::SWORD;
        d["worn_on"] = cairn::worn_on(item); // 0 for the head, then the body, the legs and the feet, or -1.
        d["covers"] = cairn::covers(item);
        d["toughness"] = cairn::toughness_of(item);
        d["warm"] = cairn::worn_on(item) >= 0 && cairn::THINGS[n].made == cairn::Made::OF_LEATHER;
        const cairn::Food *food = cairn::food_in(item);
        d["food"] = food != nullptr ? food->hunger : 0;
        d["eaten_in"] = food != nullptr ? food->ticks : 0;
        d["leaves"] = food != nullptr ? int(food->leaves) : 0;
        result.push_back(d);
    }
    return result;
}
namespace {
cairn::Dice random_dice() { return { Math::rand() }; }
} // namespace
Array CairnItems::fill_chest(int chest, int64_t seed, Vector3i cell) {
    Array result;
    ERR_FAIL_COND_V(!cairn::is_loot(uint16_t(chest)), result);
    for (const cairn::Stack &stack : cairn::fill_chest(uint16_t(chest), uint32_t(seed), cell.x, cell.y, cell.z)) result.push_back(Vector3i(stack.item, stack.count, stack.wear));
    return result;
}
int CairnItems::feed(int crop) {
    ERR_FAIL_COND_V(!cairn::is_crop(uint16_t(crop)), crop);
    cairn::Dice dice = random_dice();
    return cairn::Growing::fed(uint16_t(crop), dice);
}
bool CairnItems::tramples(int onto, double fallen) {
    cairn::Dice dice = random_dice();
    return cairn::Growing::tramples(uint16_t(onto), fallen, dice);
}
int CairnItems::becomes(int item) { return cairn::becomes(uint16_t(item)); }
double CairnItems::seconds_to_mine(int block, int held, int slower) {
    ERR_FAIL_INDEX_V(block, int(cairn::BLOCK_COUNT), -1);
    const int ticks = cairn::ticks_to_mine(uint16_t(held), uint16_t(block), MAX(slower, 1));
    return ticks < 0 ? -1 : ticks / 20.0;
}
int CairnItems::wear_from(int block, int held) {
    ERR_FAIL_INDEX_V(block, int(cairn::BLOCK_COUNT), 0);
    return cairn::wear_from(uint16_t(held), uint16_t(block));
}
Array CairnItems::list_recipes() {
    std::vector<uint16_t> items;
    for (int item = 1; item < cairn::AFTER_THINGS; ++item) if (cairn::is_item(uint16_t(item))) items.push_back(uint16_t(item));
    Array result;
    for (const cairn::Recipe &r : cairn::RECIPES) {
        const cairn::Layout layout = cairn::lay_out(r);
        const auto fitting = [&](uint16_t need) {
            PackedInt32Array found;
            if (need != cairn::AIR) for (const uint16_t item : items) if (cairn::fits(need, item)) found.push_back(item);
            return found;
        };
        Array needs, wants;
        const int places = layout.across * layout.down;
        for (int place = 0; place < places; ++place) needs.push_back(fitting(layout.needs[place]));
        for (const uint16_t need : r.needs) {
            const int count = int(std::count(layout.needs, layout.needs + places, need));
            if (need != cairn::AIR && count > 0) wants.push_back(varray(cairn::name_of(need), count, fitting(need)));
        }
        Dictionary d;
        d["makes"] = r.makes;
        d["count"] = r.count;
        d["across"] = layout.across;
        d["down"] = layout.down;
        d["any_order"] = layout.any_order;
        d["needs"] = needs;
        d["wants"] = wants;
        result.push_back(d);
    }
    return result;
}
int CairnItems::find_recipe(const PackedInt32Array &grid) {
    ERR_FAIL_COND_V(grid.size() != 4 && grid.size() != 9, -1);
    uint16_t cells[9]{};
    for (int i = 0; i < grid.size(); ++i) cells[i] = uint16_t(grid[i]);
    return cairn::find_recipe(cells, grid.size() == 4 ? 2 : 3);
}
int CairnItems::smelts_into(int item) { return cairn::smelts_into(uint16_t(item)); }
int CairnItems::burns_for(int item) { return cairn::burns_for(uint16_t(item)); }
int CairnItems::leaves_behind(int item) { return cairn::leaves_behind(uint16_t(item)); }
double CairnItems::recovered(int item, double ticks) { return cairn::recovered(uint16_t(item), float(ticks)); }
double CairnItems::drawn(int ticks) { return cairn::drawn(ticks); }
int CairnItems::shield_wear(double points) { return cairn::shield_wear(float(points)); }
