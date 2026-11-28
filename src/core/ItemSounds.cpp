// Sounds for LeviLamina: per-item sound lookup.
#include "ItemSounds.hpp"

#include <algorithm>
#include <array>
#include <initializer_list>
#include <set>
#include <string_view>
#include <utility>

namespace sounds {
namespace {

struct BlockRow {
    std::string_view id;
    std::string_view sound;
};

constexpr BlockRow kBlocks[] = {
#include "BlockSoundTable.inc"
};

bool startsWith(std::string_view s, std::string_view p) { return s.substr(0, p.size()) == p; }
bool endsWith(std::string_view s, std::string_view p) {
    return s.size() >= p.size() && s.substr(s.size() - p.size()) == p;
}
bool contains(std::string_view s, std::string_view p) { return s.find(p) != std::string_view::npos; }
bool isAnyOf(std::string_view s, std::initializer_list<std::string_view> list) {
    return std::find(list.begin(), list.end(), s) != list.end();
}
bool endsWithAny(std::string_view s, std::initializer_list<std::string_view> list) {
    return std::any_of(list.begin(), list.end(), [&](std::string_view p) { return endsWith(s, p); });
}
bool containsAny(std::string_view s, std::initializer_list<std::string_view> list) {
    return std::any_of(list.begin(), list.end(), [&](std::string_view p) { return contains(s, p); });
}

std::string_view blockSound(std::string_view id) {
    auto const it = std::lower_bound(std::begin(kBlocks), std::end(kBlocks), id,
                                     [](BlockRow const& row, std::string_view key) { return row.id < key; });
    if (it != std::end(kBlocks) && it->id == id) return it->sound;
    return {};
}

// Material of armor, tools and weapons, from the id prefix.
std::string_view armorEquip(std::string_view id) {
    if (startsWith(id, "leather_")) return "armor.equip_leather";
    if (startsWith(id, "chainmail_")) return "armor.equip_chain";
    if (startsWith(id, "iron_")) return "armor.equip_iron";
    if (startsWith(id, "golden_")) return "armor.equip_gold";
    if (startsWith(id, "diamond_")) return "armor.equip_diamond";
    if (startsWith(id, "netherite_")) return "armor.equip_netherite";
    if (startsWith(id, "copper_")) return "armor.equip_copper";
    return "armor.equip_generic";
}

std::string_view materialPlace(std::string_view id) {
    if (startsWith(id, "wooden_")) return "place.wood";
    if (startsWith(id, "stone_")) return "place.stone";
    if (startsWith(id, "iron_") || startsWith(id, "golden_")) return "place.iron";
    if (startsWith(id, "copper_")) return "place.copper";
    if (startsWith(id, "diamond_")) return "place.amethyst_block";
    if (startsWith(id, "netherite_")) return "place.netherite";
    return "place.iron";
}

bool isFood(std::string_view id) {
    return isAnyOf(id, {"apple", "golden_apple", "enchanted_golden_apple", "bread", "cookie", "melon_slice",
                        "glistering_melon_slice", "carrot", "golden_carrot", "potato", "baked_potato",
                        "poisonous_potato", "beetroot", "pumpkin_pie", "rotten_flesh", "spider_eye",
                        "fermented_spider_eye", "chorus_fruit", "popped_chorus_fruit", "dried_kelp",
                        "sweet_berries", "glow_berries", "pufferfish", "tropical_fish", "honeycomb", "sugar"}) ||
           containsAny(id, {"beef", "porkchop", "chicken", "mutton", "rabbit", "cod", "salmon", "_stew", "_soup"});
}

ItemSound ruleSound(std::string_view id) {
    // Armor and wearables: their own equip sounds.
    if (endsWithAny(id, {"_helmet", "_chestplate", "_leggings", "_boots"})) return {armorEquip(id), 0.30f, 1.15f};
    if (endsWith(id, "_horse_armor")) return {armorEquip(id), 0.30f, 1.05f};
    if (id == "elytra") return {"armor.equip_elytra", 0.30f, 1.15f};
    if (id == "wolf_armor") return {"armor.equip_wolf", 0.30f, 1.15f};
    if (id == "turtle_helmet" || id == "saddle" || id == "carved_pumpkin") return {"armor.equip_leather", 0.30f, 1.10f};
    if (id == "shield") return {"item.shield.block", 0.18f, 1.30f};
    if (id == "totem_of_undying") return {"armor.equip_gold", 0.30f, 1.30f};

    // Tools and weapons: their material.
    if (endsWithAny(id, {"_pickaxe", "_axe", "_shovel", "_hoe", "_sword"})) return {materialPlace(id), 0.28f, 1.35f};
    if (endsWith(id, "_spear")) return {"item.spear.use", 0.22f, 1.20f};
    if (id == "bow") return {"random.bow", 0.16f, 1.40f};
    if (id == "crossbow") return {"crossbow.loading.end", 0.24f, 1.20f};
    if (id == "trident") return {"item.trident.return", 0.24f, 1.20f};
    if (id == "mace") return {"mace.smash_air", 0.22f, 1.20f};
    if (endsWith(id, "arrow")) return {"random.bowhit", 0.16f, 1.50f};
    if (id == "flint_and_steel") return {"fire.ignite", 0.22f, 1.30f};
    if (id == "fire_charge") return {"item.firecharge.use", 0.16f, 1.40f};
    if (id == "spyglass") return {"item.spyglass.use", 0.30f, 1.20f};
    if (isAnyOf(id, {"shears", "compass", "recovery_compass", "lodestone_compass", "clock", "fishing_rod",
                     "carrot_on_a_stick", "warped_fungus_on_a_stick", "brush"}))
        return {"place.iron", 0.24f, 1.45f};

    // Liquids and containers.
    if (id == "water_bucket" || id == "milk_bucket") return {"bucket.fill_water", 0.28f, 1.20f};
    if (id == "lava_bucket") return {"bucket.fill_lava", 0.28f, 1.20f};
    if (id == "powder_snow_bucket") return {"bucket.fill_powder_snow", 0.28f, 1.20f};
    if (endsWith(id, "_bucket")) return {"bucket.fill_fish", 0.28f, 1.20f};
    if (id == "bucket") return {"bucket.empty_water", 0.24f, 1.30f};
    if (id == "dragon_breath") return {"bottle.dragonbreath", 0.24f, 1.20f};
    if (containsAny(id, {"potion", "bottle"})) return {"bottle.fill", 0.28f, 1.25f};

    // Paper goods.
    if (isAnyOf(id, {"book", "writable_book", "written_book", "enchanted_book", "knowledge_book", "paper", "map",
                     "empty_map", "filled_map"}) ||
        endsWith(id, "_banner_pattern") || endsWith(id, "_pottery_sherd"))
        return {"item.book.page_turn", 0.34f, 1.20f};

    // Food.
    if (isFood(id)) return {"random.eat", 0.18f, 1.45f};

    return {};
}

// Loose items named after their material; only used when the id is not a block.
ItemSound materialSound(std::string_view id) {
    // Raw materials, by what they are made of.
    if (containsAny(id, {"diamond", "emerald", "amethyst", "quartz", "lapis", "prismarine_crystals", "echo_shard",
                         "nether_star", "heart_of_the_sea"}))
        return {"place.amethyst_block", 0.28f, 1.35f};
    if (containsAny(id, {"netherite"})) return {"place.netherite", 0.28f, 1.25f};
    if (containsAny(id, {"copper"})) return {"place.copper", 0.28f, 1.30f};
    if (containsAny(id, {"iron", "gold", "chain", "_nugget", "minecart", "bell", "_trim"}))
        return {"place.iron", 0.26f, 1.35f};
    if (isAnyOf(id, {"string", "feather", "leather", "rabbit_hide", "phantom_membrane", "name_tag", "lead",
                     "rabbit_foot", "ink_sac", "glow_ink_sac", "turtle_scute", "armadillo_scute", "breeze_rod",
                     "blaze_rod", "wind_charge"}) ||
        endsWith(id, "_dye") || endsWith(id, "_bundle") || id == "bundle")
        return {"place.cloth", 0.30f, 1.25f};
    if (isAnyOf(id, {"bone", "bone_meal"})) return {"place.bone_block", 0.28f, 1.30f};
    if (isAnyOf(id, {"gunpowder", "glowstone_dust", "redstone", "blaze_powder", "sugar"}))
        return {"place.sand", 0.28f, 1.35f};
    if (isAnyOf(id, {"slime_ball", "magma_cream", "resin_clump"})) return {"use.slime", 0.28f, 1.20f};
    if (id == "honey_bottle") return {"bottle.fill", 0.28f, 1.25f};
    if (isAnyOf(id, {"coal", "charcoal", "flint", "brick", "nether_brick", "clay_ball", "netherite_scrap",
                     "resin_brick"}))
        return {"place.stone", 0.28f, 1.35f};
    if (isAnyOf(id, {"stick", "bowl"}) || endsWith(id, "_boat") || endsWith(id, "_raft") ||
        endsWith(id, "_chest_boat") || endsWith(id, "_chest_raft") || endsWith(id, "_sign") ||
        endsWith(id, "_hanging_sign"))
        return {"place.wood", 0.28f, 1.30f};
    if (endsWith(id, "_seeds") || endsWith(id, "_pod") || isAnyOf(id, {"wheat", "kelp", "nether_wart", "cocoa_beans"}))
        return {"place.grass", 0.30f, 1.30f};
    if (id == "egg" || id == "brown_egg" || id == "blue_egg") return {"mob.chicken.plop", 0.30f, 1.20f};
    if (id == "snowball") return {"place.snow", 0.30f, 1.30f};
    if (startsWith(id, "music_disc") || id == "disc_fragment_5") return {"note.harp", 0.24f, 1.20f};
    if (id == "ender_pearl" || id == "ender_eye") return {"note.chime", 0.20f, 1.30f};
    if (endsWith(id, "_spawn_egg")) return {"random.pop", 0.24f, 1.20f};
    if (startsWith(id, "firework")) return {"random.click", 0.24f, 1.20f};
    return {};
}

} // namespace

ItemSound itemSound(std::string_view itemId) {
    if (auto const colon = itemId.find(':'); colon != std::string_view::npos) itemId.remove_prefix(colon + 1);
    if (itemId.empty()) return {};
    if (auto rule = ruleSound(itemId); !rule.name.empty()) return rule;
    if (auto const block = blockSound(itemId); !block.empty()) return {block, 0.30f, 1.20f};
    if (auto material = materialSound(itemId); !material.name.empty()) return material;
    // Item forms whose block id differs (e.g. "oak_door" item vs "wooden_door" block): try the
    // common block suffix families, then a soft pop.
    if (endsWithAny(itemId, {"_door", "_trapdoor", "_fence", "_fence_gate", "_button", "_pressure_plate"}))
        return {contains(itemId, "iron") ? "place.iron" : "place.wood", 0.30f, 1.20f};
    if (endsWith(itemId, "_bed") || endsWith(itemId, "_carpet") || endsWith(itemId, "_wool"))
        return {"place.cloth", 0.30f, 1.20f};
    if (endsWith(itemId, "_candle") || itemId == "candle") return {"place.candle", 0.30f, 1.20f};
    return {"random.pop2", 0.30f, 1.20f};
}

std::vector<std::string_view> const& itemSoundNames() {
    static std::vector<std::string_view> const names = [] {
        std::set<std::string_view> all;
        for (auto const& row : kBlocks) all.insert(row.sound);
        for (std::string_view n :
             {"armor.equip_leather", "armor.equip_chain", "armor.equip_iron", "armor.equip_gold",
              "armor.equip_diamond", "armor.equip_netherite", "armor.equip_copper", "armor.equip_generic",
              "armor.equip_elytra", "armor.equip_wolf", "item.shield.block", "place.wood", "place.stone",
              "place.iron", "place.copper", "place.amethyst_block", "place.netherite", "item.spear.use",
              "random.bow", "crossbow.loading.end", "item.trident.return", "mace.smash_air", "random.bowhit",
              "fire.ignite", "item.firecharge.use", "item.spyglass.use", "bucket.fill_water", "bucket.fill_lava",
              "bucket.fill_powder_snow", "bucket.fill_fish", "bucket.empty_water", "bottle.dragonbreath",
              "bottle.fill", "item.book.page_turn", "random.eat", "place.cloth", "place.bone_block", "place.sand",
              "use.slime", "place.grass", "mob.chicken.plop", "place.snow", "note.harp", "note.chime",
              "random.pop", "random.click", "place.candle", "random.pop2"})
            all.insert(n);
        return std::vector<std::string_view>(all.begin(), all.end());
    }();
    return names;
}

} // namespace sounds
