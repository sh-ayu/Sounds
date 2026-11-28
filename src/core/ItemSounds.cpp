// Sounds for LeviLamina: per-item sound lookup.
//
// Lookup order for an item id (namespace stripped):
//   1. kRules       — items whose identity matters more than their block (armor, tools, buckets...)
//   2. kBlocks      — every vanilla block's placement sound (generated from blocks.json)
//   3. kLateRules   — loose materials and item forms whose id differs from their block id
//   4. random.pop2  — anything else (add-on items)
// Every rule names how much of the id it matches, so "chicken" food never catches
// "chicken_spawn_egg" and "iron" never catches "iron_golem_spawn_egg".
#include "ItemSounds.hpp"

#include <algorithm>
#include <set>
#include <string_view>

namespace sounds {
namespace {

struct BlockRow {
    std::string_view id;
    std::string_view sound;
};

constexpr BlockRow kBlocks[] = {
#include "BlockSoundTable.inc"
};

enum class Match { Exact, Prefix, Suffix, Contains };

struct Rule {
    Match            match;
    std::string_view pattern;
    std::string_view sound;
    float            base;
    float            pitch;
};

using enum Match;

// clang-format off
constexpr Rule kRules[] = {
    // Spawn eggs first: their names contain food and material words.
    {Suffix, "_spawn_egg", "random.pop", 0.24f, 1.20f},
    {Exact,  "spawn_egg",  "random.pop", 0.24f, 1.20f},

    // Armor and wearables: the equip sound of their material.
    {Exact,  "turtle_helmet", "armor.equip_generic", 0.30f, 1.10f},
    {Prefix, "leather_",   "armor.equip_leather",   0.30f, 1.15f},  // also leather_horse_armor
    {Prefix, "chainmail_", "armor.equip_chain",     0.30f, 1.15f},
    {Exact,  "elytra",     "armor.equip_elytra",    0.30f, 1.15f},
    {Exact,  "wolf_armor", "armor.equip_wolf",      0.30f, 1.15f},
    {Exact,  "saddle",     "armor.equip_leather",   0.30f, 1.05f},
    {Suffix, "_harness",   "armor.equip_leather",   0.30f, 1.00f},
    {Exact,  "carved_pumpkin", "armor.equip_generic", 0.30f, 1.00f},
    {Exact,  "shield",     "item.shield.block",     0.18f, 1.30f},
    {Exact,  "totem_of_undying", "armor.equip_gold", 0.30f, 1.30f},

    // Weapons and tools with a sound of their own.
    {Suffix, "_spear",     "item.spear.use",        0.22f, 1.20f},
    {Exact,  "bow",        "random.bow",            0.16f, 1.40f},
    {Exact,  "crossbow",   "crossbow.loading.end",  0.24f, 1.20f},
    {Exact,  "trident",    "item.trident.return",   0.24f, 1.20f},
    {Exact,  "mace",       "mace.smash_air",        0.22f, 1.20f},
    {Suffix, "arrow",      "random.bowhit",         0.16f, 1.50f},
    {Exact,  "flint_and_steel", "fire.ignite",      0.22f, 1.30f},
    {Exact,  "fire_charge", "item.firecharge.use",  0.16f, 1.40f},
    {Exact,  "wind_charge", "wind_charge.burst",    0.16f, 1.40f},
    {Exact,  "breeze_rod", "mob.breeze.inhale",     0.20f, 1.30f},
    {Exact,  "spyglass",   "item.spyglass.use",     0.30f, 1.20f},
    {Exact,  "shears",     "mob.sheep.shear",       0.28f, 1.20f},
    {Exact,  "brush",      "brush.generic",         0.30f, 1.20f},
    {Exact,  "fishing_rod", "random.bow",           0.20f, 0.60f},  // the vanilla cast sound
    {Suffix, "_on_a_stick", "place.wood",           0.28f, 1.35f},
    {Exact,  "lodestone_compass", "lodestone_compass.link_compass_to_lodestone", 0.16f, 1.30f},
    {Suffix, "compass",    "place.copper",          0.24f, 1.40f},
    {Exact,  "clock",      "place.iron",            0.24f, 1.30f},
    {Suffix, "_smithing_template", "place.iron",    0.24f, 1.15f},
    {Suffix, "trial_key",  "vault.insert_item",     0.24f, 1.20f},
    {Exact,  "ender_pearl", "mob.endermen.portal",  0.14f, 1.50f},
    {Exact,  "ender_eye",  "mob.endermen.portal",   0.14f, 1.30f},
    {Exact,  "experience_bottle", "random.orb",     0.24f, 1.10f},
    {Exact,  "end_crystal", "place.amethyst_cluster", 0.28f, 1.10f},

    // Liquids and bottles.
    {Exact,  "water_bucket", "bucket.fill_water",   0.28f, 1.20f},
    {Exact,  "milk_bucket",  "bucket.fill_water",   0.28f, 1.10f},
    {Exact,  "lava_bucket",  "bucket.fill_lava",    0.28f, 1.20f},
    {Exact,  "powder_snow_bucket", "bucket.fill_powder_snow", 0.28f, 1.20f},
    {Suffix, "_bucket",      "bucket.fill_fish",    0.28f, 1.20f},
    {Exact,  "bucket",       "bucket.empty_water",  0.24f, 1.30f},
    {Exact,  "dragon_breath", "bottle.dragonbreath", 0.24f, 1.20f},
    {Exact,  "honey_bottle", "random.drink_honey",  0.20f, 1.30f},
    {Suffix, "potion",       "bottle.fill",         0.28f, 1.25f},
    {Suffix, "_bottle",      "bottle.fill",         0.28f, 1.25f},

    // Paper goods.
    {Suffix, "book",         "item.book.page_turn", 0.34f, 1.20f},
    {Exact,  "paper",        "item.book.page_turn", 0.34f, 1.30f},
    {Suffix, "_map",         "item.book.page_turn", 0.34f, 1.10f},
    {Exact,  "map",          "item.book.page_turn", 0.34f, 1.10f},
    {Suffix, "_banner_pattern", "item.book.page_turn", 0.30f, 1.30f},
    {Exact,  "banner_pattern", "item.book.page_turn", 0.30f, 1.30f},

    // Food. Exact ids only: "rabbit_hide" and "music_disc_lava_chicken" are not food.
    {Exact, "apple", "random.eat", 0.18f, 1.45f}, {Exact, "golden_apple", "random.eat", 0.18f, 1.45f},
    {Exact, "enchanted_golden_apple", "random.eat", 0.18f, 1.45f}, {Exact, "bread", "random.eat", 0.18f, 1.45f},
    {Exact, "cookie", "random.eat", 0.18f, 1.50f}, {Exact, "melon_slice", "random.eat", 0.18f, 1.45f},
    {Exact, "carrot", "random.eat", 0.18f, 1.45f}, {Exact, "golden_carrot", "random.eat", 0.18f, 1.45f},
    {Exact, "potato", "random.eat", 0.18f, 1.40f}, {Exact, "baked_potato", "random.eat", 0.18f, 1.40f},
    {Exact, "poisonous_potato", "random.eat", 0.18f, 1.30f}, {Exact, "beetroot", "random.eat", 0.18f, 1.45f},
    {Exact, "pumpkin_pie", "random.eat", 0.18f, 1.40f}, {Exact, "rotten_flesh", "random.eat", 0.18f, 1.10f},
    {Exact, "spider_eye", "random.eat", 0.18f, 1.20f}, {Exact, "chorus_fruit", "random.eat", 0.18f, 1.45f},
    {Exact, "dried_kelp", "random.eat", 0.18f, 1.45f}, {Exact, "sweet_berries", "random.eat", 0.18f, 1.55f},
    {Exact, "glow_berries", "random.eat", 0.18f, 1.55f}, {Exact, "pufferfish", "random.eat", 0.18f, 1.30f},
    {Exact, "tropical_fish", "random.eat", 0.18f, 1.40f}, {Exact, "beef", "random.eat", 0.18f, 1.35f},
    {Exact, "porkchop", "random.eat", 0.18f, 1.35f}, {Exact, "chicken", "random.eat", 0.18f, 1.35f},
    {Exact, "mutton", "random.eat", 0.18f, 1.35f}, {Exact, "rabbit", "random.eat", 0.18f, 1.35f},
    {Exact, "cod", "random.eat", 0.18f, 1.35f}, {Exact, "salmon", "random.eat", 0.18f, 1.35f},
    {Prefix, "cooked_", "random.eat", 0.18f, 1.40f},
    {Suffix, "_stew", "random.eat", 0.18f, 1.35f}, {Suffix, "_soup", "random.eat", 0.18f, 1.35f},
};

// Tools and swords by material; only consulted for ids that end in a tool suffix.
constexpr Rule kTools[] = {
    {Prefix, "wooden_",    "place.wood",           0.28f, 1.35f},
    {Prefix, "stone_",     "place.stone",          0.28f, 1.35f},
    {Prefix, "iron_",      "place.iron",           0.26f, 1.35f},
    {Prefix, "golden_",    "place.iron",           0.26f, 1.45f},
    {Prefix, "copper_",    "place.copper",         0.28f, 1.30f},
    {Prefix, "diamond_",   "place.amethyst_block", 0.28f, 1.35f},
    {Prefix, "netherite_", "place.netherite",      0.28f, 1.25f},
};

// Armor by material; only consulted for ids that end in an armor suffix.
constexpr Rule kArmor[] = {
    {Prefix, "iron_",      "armor.equip_iron",      0.30f, 1.15f},
    {Prefix, "golden_",    "armor.equip_gold",      0.30f, 1.15f},
    {Prefix, "diamond_",   "armor.equip_diamond",   0.30f, 1.15f},
    {Prefix, "netherite_", "armor.equip_netherite", 0.30f, 1.15f},
    {Prefix, "copper_",    "armor.equip_copper",    0.30f, 1.15f},
};

constexpr Rule kLateRules[] = {
    // Metal tools, ingots, nuggets and raw ores.
    {Prefix, "netherite_", "place.netherite",       0.28f, 1.25f},
    {Prefix, "copper_",    "place.copper",          0.28f, 1.30f},
    {Exact,  "raw_copper", "place.copper",          0.28f, 1.30f},
    {Prefix, "iron_",      "place.iron",            0.26f, 1.35f},
    {Prefix, "golden_",    "place.iron",            0.26f, 1.45f},
    {Prefix, "gold_",      "place.iron",            0.26f, 1.45f},
    {Exact,  "raw_iron",   "place.iron",            0.26f, 1.30f},
    {Exact,  "raw_gold",   "place.iron",            0.26f, 1.40f},
    {Suffix, "minecart",   "place.iron",            0.26f, 1.10f},

    // Gems and crystals.
    {Exact, "diamond", "place.amethyst_block", 0.28f, 1.35f}, {Exact, "emerald", "place.amethyst_block", 0.28f, 1.40f},
    {Exact, "amethyst_shard", "place.amethyst_cluster", 0.28f, 1.30f},
    {Exact, "quartz", "place.amethyst_block", 0.28f, 1.30f}, {Exact, "lapis_lazuli", "place.amethyst_block", 0.28f, 1.25f},
    {Exact, "prismarine_crystals", "place.amethyst_cluster", 0.28f, 1.35f},
    {Exact, "echo_shard", "place.amethyst_cluster", 0.28f, 1.10f},
    {Exact, "nether_star", "place.amethyst_cluster", 0.28f, 1.50f},
    {Exact, "heart_of_the_sea", "place.amethyst_cluster", 0.28f, 1.00f},
    {Exact, "ghast_tear", "place.amethyst_cluster", 0.24f, 1.60f},

    // Soft goods.
    {Exact, "string", "place.cloth", 0.30f, 1.30f}, {Exact, "feather", "place.cloth", 0.26f, 1.50f},
    {Exact, "leather", "place.cloth", 0.30f, 1.10f}, {Exact, "rabbit_hide", "place.cloth", 0.30f, 1.20f},
    {Exact, "rabbit_foot", "place.cloth", 0.30f, 1.30f}, {Exact, "phantom_membrane", "place.cloth", 0.30f, 1.00f},
    {Exact, "name_tag", "item.book.page_turn", 0.30f, 1.40f}, {Exact, "lead", "place.cloth", 0.30f, 1.20f},
    {Suffix, "bundle", "place.cloth", 0.30f, 1.10f},
    {Suffix, "_dye", "place.sand", 0.24f, 1.40f}, {Exact, "dye", "place.sand", 0.24f, 1.40f},
    {Suffix, "_banner", "place.cloth", 0.30f, 1.10f}, {Exact, "banner", "place.cloth", 0.30f, 1.10f},
    {Suffix, "_cushion", "place.cloth", 0.30f, 1.10f},

    // Shells, bones and scutes.
    {Exact, "bone", "place.bone_block", 0.28f, 1.30f}, {Exact, "bone_meal", "item.bone_meal.use", 0.20f, 1.30f},
    {Suffix, "_scute", "place.bone_block", 0.26f, 1.40f}, {Exact, "goat_horn", "place.bone_block", 0.28f, 1.10f},
    {Exact, "nautilus_shell", "place.coral", 0.28f, 1.20f}, {Exact, "shulker_shell", "mob.shulker.close", 0.16f, 1.30f},
    {Suffix, "_pottery_sherd", "place.stone", 0.26f, 1.40f},

    // Powders, goo and odd materials.
    {Exact, "gunpowder", "place.sand", 0.26f, 1.20f}, {Exact, "glowstone_dust", "place.sand", 0.26f, 1.40f},
    {Exact, "redstone", "place.sand", 0.26f, 1.30f}, {Exact, "blaze_powder", "place.sand", 0.26f, 1.50f},
    {Exact, "sugar", "place.sand", 0.24f, 1.55f}, {Exact, "concrete_powder", "place.sand", 0.28f, 1.20f},
    {Exact, "slime_ball", "use.slime", 0.28f, 1.20f}, {Exact, "magma_cream", "use.slime", 0.28f, 1.00f},
    {Exact, "resin_clump", "use.slime", 0.28f, 1.30f}, {Exact, "honeycomb", "place.honey_block", 0.28f, 1.30f},
    {Suffix, "ink_sac", "use.slime", 0.24f, 1.40f},
    {Exact, "blaze_rod", "place.basalt", 0.26f, 1.40f},
    {Exact, "coal", "place.stone", 0.28f, 1.30f}, {Exact, "charcoal", "place.wood", 0.28f, 1.40f},
    {Exact, "flint", "place.stone", 0.28f, 1.45f}, {Exact, "brick", "place.stone", 0.28f, 1.25f},
    {Exact, "netherbrick", "place.nether_brick", 0.28f, 1.30f}, {Exact, "nether_brick", "place.nether_brick", 0.28f, 1.30f},
    {Exact, "resin_brick", "place.stone", 0.28f, 1.30f}, {Exact, "clay_ball", "place.gravel", 0.28f, 1.30f},
    {Exact, "prismarine_shard", "place.stone", 0.28f, 1.35f},
    {Exact, "fermented_spider_eye", "use.slime", 0.24f, 1.20f},
    {Exact, "glistering_melon_slice", "place.iron", 0.24f, 1.55f},
    {Exact, "popped_chorus_fruit", "place.stone", 0.24f, 1.55f},

    // Wood goods and plants.
    {Exact, "stick", "place.wood", 0.26f, 1.50f}, {Exact, "bowl", "place.wood", 0.28f, 1.30f},
    {Suffix, "_boat", "place.wood", 0.30f, 1.10f}, {Exact, "boat", "place.wood", 0.30f, 1.10f},
    {Suffix, "_raft", "place.bamboo_wood", 0.30f, 1.10f},
    {Suffix, "_sign", "place.wood", 0.30f, 1.20f}, {Exact, "armor_stand", "place.wood", 0.30f, 1.00f},
    {Exact, "painting", "place.wood", 0.30f, 1.10f}, {Suffix, "frame", "block.itemframe.place", 0.30f, 1.20f},
    {Suffix, "_seeds", "place.grass", 0.30f, 1.30f}, {Suffix, "_pod", "place.grass", 0.30f, 1.30f},
    {Exact, "cocoa_beans", "place.grass", 0.30f, 1.30f}, {Exact, "wheat", "place.grass", 0.30f, 1.20f},
    {Exact, "sugar_cane", "place.grass", 0.30f, 1.20f}, {Exact, "grass_block", "place.grass", 0.30f, 1.10f},

    // Other loose items.
    {Suffix, "egg", "mob.chicken.plop", 0.30f, 1.20f},
    {Exact, "snowball", "place.snow", 0.30f, 1.30f},
    {Prefix, "music_disc", "place.stone", 0.24f, 1.60f}, {Prefix, "disc_fragment", "place.stone", 0.24f, 1.70f},
    {Prefix, "firework", "place.sand", 0.24f, 1.30f},
    {Exact, "comparator", "place.stone", 0.28f, 1.30f}, {Exact, "repeater", "place.stone", 0.28f, 1.30f},
    {Exact, "sea_lantern", "place.stone", 0.28f, 1.30f}, {Prefix, "stone_block_slab", "place.stone", 0.28f, 1.20f},
    {Prefix, "double_stone_block_slab", "place.stone", 0.28f, 1.20f},

    // Item forms of blocks whose block id differs from the item id.
    {Suffix, "_door", "place.wood", 0.30f, 1.20f}, {Suffix, "_trapdoor", "place.wood", 0.30f, 1.20f},
    {Suffix, "_fence", "place.wood", 0.30f, 1.20f}, {Suffix, "_fence_gate", "place.wood", 0.30f, 1.20f},
    {Suffix, "_button", "place.wood", 0.28f, 1.40f}, {Suffix, "_pressure_plate", "place.wood", 0.28f, 1.30f},
    {Suffix, "_bed", "place.wood", 0.30f, 1.10f}, {Suffix, "_carpet", "place.cloth", 0.30f, 1.20f},
    {Suffix, "_wool", "place.cloth", 0.30f, 1.20f}, {Suffix, "candle", "place.candle", 0.30f, 1.20f},
};

// The vanilla client also names some block items "item.<block>" (bed, cake, wheat, ...).
constexpr Rule kItemPrefixed[] = {
    {Exact, "bed", "place.wood", 0.30f, 1.10f}, {Exact, "cake", "place.cloth", 0.30f, 1.20f},
    {Exact, "wheat", "place.grass", 0.30f, 1.20f}, {Exact, "beetroot", "place.grass", 0.30f, 1.20f},
    {Exact, "reeds", "place.grass", 0.30f, 1.20f}, {Exact, "kelp", "place.grass", 0.30f, 1.20f},
    {Exact, "nether_wart", "place.nether_wart", 0.30f, 1.20f},
    {Exact, "nether_sprouts", "place.nether_sprouts", 0.30f, 1.20f},
    {Exact, "brewing_stand", "place.stone", 0.28f, 1.20f}, {Exact, "cauldron", "place.iron", 0.28f, 1.00f},
    {Exact, "hopper", "place.iron", 0.28f, 1.10f}, {Exact, "flower_pot", "place.stone", 0.28f, 1.40f},
    {Exact, "campfire", "place.wood", 0.30f, 1.00f}, {Exact, "soul_campfire", "place.wood", 0.30f, 0.90f},
    {Exact, "frame", "block.itemframe.place", 0.30f, 1.20f},
    {Exact, "glow_frame", "block.itemframe.place", 0.30f, 1.30f},
    {Exact, "straw_bed", "place.grass", 0.30f, 1.10f},
    {Exact, "camera", "random.click", 0.24f, 1.00f},
};
// clang-format on

bool matches(Rule const& rule, std::string_view id) {
    auto const& p = rule.pattern;
    switch (rule.match) {
    case Exact: return id == p;
    case Prefix: return id.size() >= p.size() && id.substr(0, p.size()) == p;
    case Suffix: return id.size() >= p.size() && id.substr(id.size() - p.size()) == p;
    case Contains: return id.find(p) != std::string_view::npos;
    }
    return false;
}

template <std::size_t N>
Rule const* find(Rule const (&rules)[N], std::string_view id) {
    for (auto const& rule : rules) {
        if (matches(rule, id)) return &rule;
    }
    return nullptr;
}

bool isTool(std::string_view id) {
    for (std::string_view suffix : {"_pickaxe", "_axe", "_shovel", "_hoe", "_sword"}) {
        if (id.size() >= suffix.size() && id.substr(id.size() - suffix.size()) == suffix) return true;
    }
    return false;
}

bool isArmorPiece(std::string_view id) {
    for (std::string_view suffix : {"_helmet", "_chestplate", "_leggings", "_boots", "_horse_armor", "_nautilus_armor"}) {
        if (id.size() >= suffix.size() && id.substr(id.size() - suffix.size()) == suffix) return true;
    }
    return false;
}

std::string_view blockSound(std::string_view id) {
    auto const it = std::lower_bound(std::begin(kBlocks), std::end(kBlocks), id,
                                     [](BlockRow const& row, std::string_view key) { return row.id < key; });
    if (it != std::end(kBlocks) && it->id == id) return it->sound;
    return {};
}

ItemSound fromRule(Rule const& rule) { return {rule.sound, rule.base, rule.pitch}; }

} // namespace

ItemSound itemSound(std::string_view itemId) {
    if (auto const colon = itemId.find(':'); colon != std::string_view::npos) itemId.remove_prefix(colon + 1);
    if (itemId.empty()) return {};
    if (itemId.starts_with("item.")) {
        itemId.remove_prefix(5);
        if (auto const* rule = find(kItemPrefixed, itemId)) return fromRule(*rule);
    }
    if (isArmorPiece(itemId)) {
        if (auto const* rule = find(kArmor, itemId)) return fromRule(*rule);
    }
    if (isTool(itemId)) {
        if (auto const* rule = find(kTools, itemId)) return fromRule(*rule);
    }
    if (auto const* rule = find(kRules, itemId)) return fromRule(*rule);
    if (auto const block = blockSound(itemId); !block.empty()) return {block, 0.30f, 1.20f};
    if (auto const* rule = find(kLateRules, itemId)) return fromRule(*rule);
    return {"random.pop2", 0.30f, 1.20f};
}

std::vector<std::string_view> const& itemSoundNames() {
    static std::vector<std::string_view> const names = [] {
        std::set<std::string_view> all{"random.pop2"};
        for (auto const& row : kBlocks) all.insert(row.sound);
        for (auto const& rule : kRules) all.insert(rule.sound);
        for (auto const& rule : kArmor) all.insert(rule.sound);
        for (auto const& rule : kTools) all.insert(rule.sound);
        for (auto const& rule : kLateRules) all.insert(rule.sound);
        for (auto const& rule : kItemPrefixed) all.insert(rule.sound);
        return std::vector<std::string_view>(all.begin(), all.end());
    }();
    return names;
}

} // namespace sounds
