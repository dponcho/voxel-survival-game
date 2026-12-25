#pragma once
#include "items.h"
#include <algorithm>

namespace cairn {
// How hard blows are and what armour takes off them, by the rules of Java Edition 1.19 as the
// Minecraft wiki describes them. Points count half hearts, and time counts in ticks, of which
// there are 20 in a second.

enum Difficulty : int { PEACEFUL, EASY, NORMAL, HARD };

// ---- Blows ----------------------------------------------------------------

// What a blow with something in the hand costs at full strength, how many of those there can
// be in a second, and how much it wears the thing out.
struct Weapon {
    float points, a_second;
    int wear;
};
constexpr Weapon weapon_of(uint16_t item) {
    // By what they are made of, as in Made.
    constexpr float AXES[] = { 1, 7, 9, 9, 7, 9, 1 }, AXES_A_SECOND[] = { 4, 0.8f, 0.8f, 0.9f, 1, 1, 4 }, HOES_A_SECOND[] = { 4, 1, 2, 3, 1, 4, 4 };
    const int made = is_thing(item) ? int(THINGS[item - FIRST_THING].made) : 0;
    const float harder = float(make_of(item).harder);
    switch (tool_of(item)) {
        case Tool::SWORD: return { 4 + harder, 1.6f, 1 };
        case Tool::AXE: return { AXES[made], AXES_A_SECOND[made], 2 };
        case Tool::PICKAXE: return { 2 + harder, 1.2f, 2 };
        case Tool::SHOVEL: return { 2.5f + harder, 1, 2 };
        case Tool::HOE: return { 1, HOES_A_SECOND[made], 2 };
        default: return { 1, 4, 0 };
    }
}
// How far the arm has recovered so many ticks after the last blow, from 0 to 1.
constexpr float recovered(uint16_t item, float ticks) { return std::clamp(ticks * weapon_of(item).a_second / 20, 0.0f, 1.0f); }
// The share of its strength that a blow has then. A quick one is worth little.
constexpr float strength_at(float recovered) { return 0.2f + 0.8f * recovered * recovered; }
constexpr float STRONG_FROM = 0.9f; // Only from here on a blow can be more than just a blow.
constexpr float CRITICAL = 1.5f;
constexpr double BLOW_REACH = 3, SHOVE = 0.4, SPRINT_SHOVE = 0.5; // In blocks, and in blocks per tick.

// Somebody strikes.
struct Swing {
    uint16_t item = AIR;
    float recovered = 1;
    bool falls = false;   // On the way down through the air, with nothing to hold on to.
    bool sprints = false;
    bool stands = false;  // On the ground, and no faster than at a slow walk.
};
struct Blow {
    float points;
    bool strong, critical, sweeps, shoves;
};
constexpr Blow blow_of(const Swing &swing) {
    Blow blow{ weapon_of(swing.item).points * strength_at(swing.recovered), swing.recovered > STRONG_FROM, false, false, false };
    blow.shoves = blow.strong && swing.sprints;
    blow.critical = blow.strong && swing.falls && !swing.sprints;
    blow.sweeps = blow.strong && swing.stands && !blow.shoves && !blow.critical && tool_of(swing.item) == Tool::SWORD;
    if (blow.critical) blow.points *= CRITICAL;
    return blow;
}

// ---- Bow and shield -------------------------------------------------------

constexpr int DRAWN = 20;          // Ticks until a bow is fully drawn.
constexpr int SHIELD_IS_UP = 5;    // Ticks until a shield keeps anything off.
constexpr float ARROW_SPEED = 3;   // Of a fully drawn bow, in blocks per tick,
constexpr float ARROW_POINTS = 2;  // and what it costs for each block per tick.
// How far a bow is drawn after so many ticks. Below a tenth no arrow leaves it.
constexpr float drawn(int ticks) {
    const float t = float(ticks) / DRAWN;
    return std::min((t * t + 2 * t) / 3, 1.0f);
}
// What a hit on a shield wears it out.
constexpr int shield_wear(float points) { return points >= 3 ? 1 + int(points) : 0; }

// ---- Armour ---------------------------------------------------------------

constexpr int covers(uint16_t item) { return worn_on(item) < 0 ? 0 : make_of(item).covers[worn_on(item)]; }
constexpr int toughness_of(uint16_t item) { return worn_on(item) < 0 ? 0 : make_of(item).toughness; }
// What is left of a hit. Every point of armour takes off a twenty-fifth, but hard hits get
// through more easily, and that less so if the armour is tough.
constexpr float through_armour(float points, float armour, float toughness) {
    return points * (1 - std::clamp(armour - points / (2 + toughness / 4), armour * 0.2f, 20.0f) / 25);
}
// What a hit wears out every piece of armour.
constexpr int armour_wear(float points) { return points <= 0 ? 0 : std::max(1, int(points / 4)); }

// How hard creatures hit the player.
constexpr float at_difficulty(float points, int difficulty) {
    return difficulty == PEACEFUL ? 0.0f : difficulty == EASY ? std::min(points / 2 + 1, points) : difficulty == HARD ? points * 1.5f : points;
}
} // namespace cairn
