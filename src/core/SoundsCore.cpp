// Sounds for LeviLamina (Minecraft Bedrock client) - core logic (no LeviLamina dependency).
// Config parsing, item classification and event to vanilla-sound mapping.
//
// Every sound name emitted by SoundPlanner::plan() exists in vanilla Bedrock's
// resource_packs/vanilla/sounds/sound_definitions.json (checked against the 1.21.x vanilla packs).
// This file is pure ASCII on purpose: the project builds with a non-UTF-8 MSVC code page.

#include "SoundsCore.hpp"
#include "ItemSounds.hpp"

#include <algorithm>
#include <set>
#include <array>
#include <cmath>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <string_view>

namespace sounds {

namespace {

namespace json = nlohmann;
using Json     = json::json;

constexpr std::size_t kCategoryCount = static_cast<std::size_t>(Category::Count);

constexpr std::array<std::string_view, kCategoryCount> kCategoryKeys{
    "hotbar", "screen", "inventory", "drop", "chat", "typing", "effects",
};

// ---------------------------------------------------------------------------------------------
// Value helpers: every getter is total — wrong types fall back to the current value.
// ---------------------------------------------------------------------------------------------

Json* findKey(Json& obj, std::string_view key) {
    if (!obj.is_object()) return nullptr;
    auto it = obj.find(std::string(key));
    if (it == obj.end()) return nullptr;
    return &it.value();
}

void readBool(Json const& obj, std::string_view key, bool& out) {
    if (auto* v = findKey(const_cast<Json&>(obj), key); v && v->is_boolean()) out = v->get<bool>();
}

void readInt(Json const& obj, std::string_view key, int& out) {
    auto* v = findKey(const_cast<Json&>(obj), key);
    if (!v || !v->is_number()) return;
    double const d = v->get<double>();
    if (!std::isfinite(d)) return;
    out = static_cast<int>(std::clamp(d, -1.0e9, 1.0e9));
}

void readFloat(Json const& obj, std::string_view key, float& out) {
    auto* v = findKey(const_cast<Json&>(obj), key);
    if (!v || !v->is_number()) return;
    double const d = v->get<double>();
    if (std::isfinite(d)) out = static_cast<float>(d);
}

// Round to 4 decimals so float noise does not leak into the pretty JSON.
double round4(float value) { return std::round(static_cast<double>(value) * 10000.0) / 10000.0; }

// ---------------------------------------------------------------------------------------------
// Item classification helpers
// ---------------------------------------------------------------------------------------------

std::string_view stripNamespace(std::string_view id) {
    auto const pos = id.find(':');
    return pos == std::string_view::npos ? id : id.substr(pos + 1);
}

bool hasSuffix(std::string_view s, std::string_view suffix) {
    return s.size() >= suffix.size() && s.compare(s.size() - suffix.size(), suffix.size(), suffix) == 0;
}

bool hasPrefix(std::string_view s, std::string_view prefix) {
    return s.size() >= prefix.size() && s.compare(0, prefix.size(), prefix) == 0;
}

bool hasAnyPrefix(std::string_view s, std::initializer_list<std::string_view> prefixes) {
    for (auto p : prefixes) {
        if (hasPrefix(s, p)) return true;
    }
    return false;
}

bool hasAnySuffix(std::string_view s, std::initializer_list<std::string_view> suffixes) {
    for (auto x : suffixes) {
        if (hasSuffix(s, x)) return true;
    }
    return false;
}

bool isAnyOf(std::string_view s, std::initializer_list<std::string_view> values) {
    for (auto v : values) {
        if (s == v) return true;
    }
    return false;
}

// Whole-word match: a keyword is a word when bounded by the start/end of the id or a '_'.
// "gold" matches "gold_ingot" but never "golden_apple"; "grass" matches "grass_block", not "tall_grass".
bool hasWord(std::string_view s, std::string_view word) {
    std::size_t pos = 0;
    while ((pos = s.find(word, pos)) != std::string_view::npos) {
        bool const        startOk = pos == 0 || s[pos - 1] == '_';
        std::size_t const end     = pos + word.size();
        bool const        endOk   = end == s.size() || s[end] == '_';
        if (startOk && endOk) return true;
        pos = end;
    }
    return false;
}

bool hasAnyWord(std::string_view s, std::initializer_list<std::string_view> words) {
    for (auto w : words) {
        if (hasWord(s, w)) return true;
    }
    return false;
}

// A small, explicit list of non-vanilla ids (misc goods) so they sound like carried items rather
// than defaulting to Generic. This is additive only: namespaces other than "minecraft" still follow
// the same keyword rules below.
bool isMiscGood(std::string_view id) {
    return isAnyOf(id, {"crystal", "shard", "key", "token", "coin", "gemstone", "artifact", "relic", "orb",
                        "ticket", "voucher", "crate", "permit", "license", "pass", "badge", "medal", "trophy"});
}

// Rule-based classification. Order matters: specific families first, then material words, then Generic.
ItemKind kindOfName(std::string_view id) {
    if (id.empty()) return ItemKind::Generic;

    // --- Tools and weapons -------------------------------------------------------------------
    // --- Tools and weapons -------------------------------------------------------------------
    if (hasAnySuffix(id, {"_sword", "_spear"})) return ItemKind::Weapon;
    // Real Bedrock axes (iron_axe, netherite_axe, ...) are tools. Only 1.21.9+ battle axes
    // (wooden_battle_axe and friends) read as weapons.
    if (hasAnySuffix(id, {"_battle_axe"})) return ItemKind::Weapon;
    if (hasAnySuffix(id, {"_pickaxe", "_axe", "_shovel", "_hoe"})) return ItemKind::Tool;
    if (isAnyOf(id, {"shears", "flint_and_steel", "fishing_rod", "carrot_on_a_stick", "warped_fungus_on_a_stick",
                     "brush"}))
        return ItemKind::Tool;
    if (isAnyOf(id, {"bow", "crossbow", "trident", "mace", "arrow", "spectral_arrow", "tipped_arrow"}))
        return ItemKind::Weapon;

    // --- Armor -------------------------------------------------------------------------------
    if (isAnyOf(id, {"shield", "elytra", "turtle_helmet"})) return ItemKind::Armor;
    if (hasAnySuffix(id, {"_helmet", "_chestplate", "_leggings", "_boots"})) return ItemKind::Armor;
    if (hasAnyPrefix(id, {"player_head"})) return ItemKind::Armor;

    // --- Potions / bottles (before Glass: glass_bottle is not a block) -----------------------
    if (isAnyOf(id, {"glass_bottle", "honey_bottle", "dragon_breath", "experience_bottle", "ominous_bottle",
                     "potion", "splash_potion", "lingering_potion"}))
        return ItemKind::Potion;

    // --- Glass (before buckets so "bucket" never becomes Glass) ------------------------------
    if (isAnyOf(id, {"glass", "tinted_glass", "glass_pane"})) return ItemKind::Glass;
    if (hasAnySuffix(id, {"_glass", "_glass_pane", "_shulker_box", "_bundle"})) return ItemKind::Glass;

    // --- Buckets (any "*_bucket" or the plain "bucket") --------------------------------------
    if (hasSuffix(id, "bucket")) return ItemKind::Bucket;

    // --- Paper: books, maps, discs, tags -----------------------------------------------------
    if (isAnyOf(id, {"paper", "book", "writable_book", "written_book", "book_and_quill", "map", "filled_map",
                     "empty_map", "map_filled", "knowledge_book", "name_tag", "honeycomb"}))
        return ItemKind::Paper;
    if (hasAnyPrefix(id, {"music_disc", "record_"})) return ItemKind::Paper;

    // --- Food --------------------------------------------------------------------------------
    if (isAnyOf(id, {"apple", "golden_apple", "enchanted_golden_apple", "bread", "cookie", "cake", "mushroom_stew",
                     "rabbit_stew", "beetroot_soup", "suspicious_stew", "pumpkin_pie", "sweet_berries", "glow_berries",
                     "melon_slice", "chorus_fruit", "popped_chorus_fruit", "golden_carrot", "baked_potato",
                     "poisonous_potato", "beetroot", "beef", "porkchop", "chicken", "mutton", "rabbit", "cod", "salmon",
                     "tropical_fish", "pufferfish", "dried_kelp", "egg"}))
        return ItemKind::Food;
    if (hasAnyPrefix(id, {"cooked_", "raw_"})) return ItemKind::Food;

    // --- Soil and loose ground ----------------------------------------------------------------
    if (isAnyOf(id, {"dirt", "coarse_dirt", "rooted_dirt", "grass_block", "dirt_path", "gravel", "sand", "red_sand",
                     "clay", "clay_ball", "mud", "packed_mud", "soul_sand", "soul_soil", "podzol", "mycelium",
                     "farmland", "moss_block", "snowball", "snow", "snow_layer", "deepslate", "tuff", "mud_bricks",
                     "flint"}))
        return ItemKind::Dirt;
    if (hasSuffix(id, "_concrete_powder")) return ItemKind::Dirt;

    // --- Wool family -------------------------------------------------------------------------
    if (hasAnySuffix(id, {"_wool", "_carpet", "_bed", "_banner"})) return ItemKind::Wool;
    if (isAnyOf(id, {"white_carpet", "carpet"})) return ItemKind::Wool;

    // --- Metals ------------------------------------------------------------------------------
    if (hasAnySuffix(id, {"_ingot", "_nugget"})) return ItemKind::Metal;
    if (isAnyOf(id, {"iron_block", "gold_block", "copper_block", "netherite_block", "raw_iron_block", "raw_gold_block",
                     "raw_copper_block", "chain", "anvil", "chipped_anvil", "damaged_anvil", "bell", "lodestone",
                     "hopper", "iron_bars", "iron_door", "iron_trapdoor", "light_weighted_pressure_plate",
                     "heavy_weighted_pressure_plate", "compass", "recovery_compass", "clock", "lightning_rod",
                     "cauldron", "rail", "activator_rail", "detector_rail", "golden_rail"}))
        return ItemKind::Metal;

    // --- Ores (stone that glints) --------------------------------------------------------------
    if (hasSuffix(id, "_ore")) return ItemKind::Gem;

    // --- Gems and crystals -------------------------------------------------------------------
    if (isAnyOf(id, {"coal", "charcoal", "coal_block", "redstone", "redstone_block", "redstone_dust", "gunpowder",
                     "quartz", "amethyst_shard", "amethyst_block", "echo_shard", "glowstone_dust", "glowstone"}))
        return ItemKind::Gem;
    if (hasWord(id, "diamond") || hasWord(id, "emerald") || hasWord(id, "lapis")) return ItemKind::Gem;

    // --- Stone -------------------------------------------------------------------------------
    if (isAnyOf(id, {"stone", "cobblestone", "netherrack", "obsidian", "crying_obsidian", "andesite", "diorite",
                     "granite", "basalt", "polished_basalt", "blackstone", "brick", "prismarine", "calcite",
                     "dripstone_block", "pointed_dripstone", "amethyst_cluster", "furnace", "blast_furnace", "smoker",
                     "stonecutter_block", "grindstone", "nether_brick", "terracotta", "end_stone"}))
        return ItemKind::Stone;
    if (hasAnySuffix(id, {"_stone", "_bricks", "_sandstone", "_terracotta", "_tiles", "_concrete", "_cobblestone"}))
        return ItemKind::Stone;

    // --- Plants ------------------------------------------------------------------------------
    if (hasAnySuffix(id, {"_sapling", "_leaves", "_log", "_wood", "_planks", "_stem", "_hyphae", "_roots", "_flower",
                          "_tulip", "_seed", "_seeds", "_spore_blossom", "_crop", "_plant", "_fungus", "_sprouts",
                          "_bud", "_petal"}))
        return ItemKind::Plant;
    if (isAnyOf(id, {"short_grass", "grass", "tall_grass", "fern", "large_fern", "dead_bush", "dandelion", "poppy",
                     "cornflower", "lily_of_the_valley", "wheat", "sugar_cane", "vine", "cactus", "bamboo", "sugar",
                     "stick", "sea_pickle", "kelp", "lily_pad", "azalea", "flowering_azalea", "cocoa_beans",
                     "rose_bush", "peony", "sunflower", "lilac", "carrot", "potato", "beetroot_seeds", "pumpkin",
                     "melon", "chorus_plant", "glow_lichen", "hanging_roots", "big_dripleaf"}))
        return ItemKind::Plant;

    // --- Remaining wood items without a distinctive suffix -----------------------------------
    if (hasAnySuffix(id, {"_table", "_boat", "_chest_boat", "_raft", "_raft_with_chest"})) return ItemKind::Wood;
    if (isAnyOf(id, {"crafting_table", "fletching_table", "smithing_table", "cartography_table", "scaffolding",
                     "composter", "barrel", "chest", "trapped_chest", "oak_boat", "chest_boat", "bamboo_raft", "bowl",
                     "sign", "ladder", "painting", "item_frame", "glow_item_frame", "brewing_stand", "bookshelf",
                     "chiseled_bookshelf", "lectern", "jukebox", "note_block", "torch", "lantern", "soul_torch",
                     "soul_lantern", "campfire", "soul_campfire", "beehive", "bee_nest"}))
        return ItemKind::Wood;

    // --- Misc goods (carried items, non-block oddities) --------------------------------------
    if (isMiscGood(id)) return ItemKind::Generic;
    if (hasAnySuffix(id, {"_stairs", "_slab", "_fence", "_fence_gate", "_door", "_trapdoor", "_wall", "_button",
                          "_pressure_plate", "_sign", "_candle", "_carpet"}))
        return ItemKind::Generic;

    return ItemKind::Generic;
}

// ---------------------------------------------------------------------------------------------
// Planner tables
// ---------------------------------------------------------------------------------------------

struct SoundProfile {
    std::string_view name;
    float            base  = 0.3f; // pre-multiplier volume (UI feedback stays quiet)
    float            pitch = 1.0f;
};

// Per-kind sounds. Vanilla Bedrock has no per-material pick-up sound, so we borrow the closest
// existing family: `dig.*` (block break / item frame), `note.*` (metal & gem chime), `armor.*`.
SoundProfile pickupProfileFor(ItemKind kind) {
    switch (kind) {
    case ItemKind::Wood: return {"dig.wood", 0.36f, 1.05f};
    case ItemKind::Stone: return {"dig.stone", 0.30f, 1.10f};
    case ItemKind::Metal: return {"note.iron_xylophone", 0.22f, 1.20f};
    case ItemKind::Gem: return {"note.pling", 0.22f, 1.35f};
    case ItemKind::Glass: return {"random.glass", 0.24f, 1.25f};
    case ItemKind::Wool: return {"dig.cloth", 0.34f, 1.10f};
    case ItemKind::Dirt: return {"dig.gravel", 0.34f, 1.00f};
    case ItemKind::Plant: return {"dig.grass", 0.34f, 1.15f};
    case ItemKind::Tool: return {"dig.wood", 0.30f, 1.30f};
    case ItemKind::Weapon: return {"note.hat", 0.26f, 1.25f};
    case ItemKind::Armor: return {"armor.equip_leather", 0.28f, 1.20f};
    case ItemKind::Food: return {"random.burp", 0.20f, 1.35f};
    case ItemKind::Potion: return {"random.glass", 0.22f, 1.45f};
    case ItemKind::Paper: return {"item.book.page_turn", 0.30f, 1.20f};
    case ItemKind::Bucket: return {"bucket.fill_water", 0.26f, 1.20f};
    case ItemKind::Generic:
    default: return {"random.pop2", 0.30f, 1.20f};
    }
}

SoundProfile placeProfileFor(ItemKind kind) {
    auto p  = pickupProfileFor(kind);
    if (kind == ItemKind::Generic) p.name = "random.click";
    p.pitch = p.pitch * 0.92f;
    return p;
}

// Rate limit per category (ms). Hotbar 25; Inventory and Drop share inventoryMinIntervalMs;
// Typing uses typingMinIntervalMs; every other category is unlimited (0).
int rateLimitFor(Category c, Config const& cfg) {
    switch (c) {
    case Category::Hotbar: return 25;
    case Category::Inventory:
    case Category::Drop: return cfg.inventoryMinIntervalMs;
    case Category::Typing: return cfg.typingMinIntervalMs;
    default: return 0;
    }
}

// The item's own sound (see ItemSounds.cpp), with the event's pitch factor applied.
std::optional<SoundProfile> fromItem(std::string_view itemId, float pitchFactor) {
    auto const sound = itemSound(itemId);
    if (sound.name.empty()) return std::nullopt;
    return SoundProfile{sound.name, sound.base, sound.pitch * pitchFactor};
}

float pitchForHotbarSlot(int slot) { return 1.0f + 0.05f * static_cast<float>(std::clamp(slot, 0, 8)); }

// Deterministic uniform jitter in [-amount, +amount] derived from the caller's seed.
float jitterFromSeed(std::uint32_t seed, float amount) {
    if (!(amount > 0.0f)) return 0.0f;
    seed ^= seed >> 16;
    seed *= 0x7feb352dU;
    seed ^= seed >> 15;
    seed *= 0x846ca68bU;
    seed ^= seed >> 16;
    float const unit = static_cast<float>(seed) / 4294967295.0f; // [0, 1]
    return (unit * 2.0f - 1.0f) * amount;
}

} // namespace

// ---------------------------------------------------------------------------------------------
// Config
// ---------------------------------------------------------------------------------------------

std::string_view categoryKey(Category c) {
    auto const i = static_cast<std::size_t>(c);
    return i < kCategoryKeys.size() ? kCategoryKeys[i] : std::string_view{};
}

Category categoryOf(UiEvent e) {
    switch (e) {
    case UiEvent::HotbarSelect: return Category::Hotbar;
    case UiEvent::InventoryOpen:
    case UiEvent::InventoryClose:
    case UiEvent::ContainerOpen:
    case UiEvent::ContainerClose: return Category::Screen;
    case UiEvent::SlotPickup:
    case UiEvent::SlotPlace:
    case UiEvent::SlotQuickMove:
    case UiEvent::OffhandSwap: return Category::Inventory;
    case UiEvent::ItemDrop: return Category::Drop;
    case UiEvent::ChatOpen:
    case UiEvent::ChatClose:
    case UiEvent::MessageSent: return Category::Chat;
    case UiEvent::KeyTyped:
    case UiEvent::Backspace: return Category::Typing;
    case UiEvent::EffectAdded:
    case UiEvent::EffectRemoved: return Category::Effects;
    case UiEvent::Count:
    default: return Category::Count;
    }
}

Config parseConfig(std::string_view jsonText, std::string* error) {
    Config cfg{};

    auto fail = [&](std::string msg) {
        if (error) *error = std::move(msg);
        return cfg;
    };
    auto note = [&](std::string msg) {
        if (error) *error = std::move(msg);
    };

    if (jsonText.find_first_not_of(" \t\r\n") == std::string_view::npos) return fail("config is empty");

    Json root;
    try {
        root = Json::parse(jsonText.begin(), jsonText.end(), nullptr, true, false);
    } catch (std::exception const& e) {
        return fail(std::string("invalid JSON: ") + e.what());
    } catch (...) {
        return fail("invalid JSON");
    }

    if (!root.is_object()) return fail("config root is not an object");

    try {
        int   version = cfg.version;
        int   typing  = cfg.typingMinIntervalMs;
        int   inv     = cfg.inventoryMinIntervalMs;
        float jitter  = cfg.pitchJitter;

        readInt(root, "version", version);
        readBool(root, "enabled", cfg.enabled);
        readFloat(root, "masterVolume", cfg.masterVolume);
        readBool(root, "hotbarPitchBySlot", cfg.hotbarPitchBySlot);
        readFloat(root, "pitchJitter", jitter);
        readInt(root, "typingMinIntervalMs", typing);
        readInt(root, "inventoryMinIntervalMs", inv);

        cfg.version                = std::max(version, 1);
        cfg.masterVolume           = std::clamp(cfg.masterVolume, 0.0f, 2.0f);
        cfg.pitchJitter            = std::clamp(jitter, 0.0f, 0.2f);
        cfg.typingMinIntervalMs    = std::clamp(typing, 0, 1000);
        cfg.inventoryMinIntervalMs = std::clamp(inv, 0, 1000);

        Json* cats = findKey(root, "categories");
        if (cats && cats->is_object()) {
            for (std::size_t i = 0; i < kCategoryCount; ++i) {
                Json* cat = findKey(*cats, kCategoryKeys[i]);
                if (!cat || !cat->is_object()) continue;
                auto& target = cfg.categories[i];
                readBool(*cat, "enabled", target.enabled);
                readFloat(*cat, "volume", target.volume);
                target.volume = std::clamp(target.volume, 0.0f, 2.0f);
            }
        } else if (cats && !cats->is_null()) {
            note("'categories' is not an object; using defaults");
        }
    } catch (...) {
        note("unexpected error while reading config; defaults used where necessary");
    }
    return cfg;
}

std::string serializeConfig(Config const& config) {
    try {
        Json root            = Json::object();
        root["version"]      = config.version;
        root["enabled"]      = config.enabled;
        root["masterVolume"] = round4(config.masterVolume);

        Json cats = Json::object();
        for (std::size_t i = 0; i < kCategoryCount; ++i) {
            Json cat         = Json::object();
            cat["enabled"]   = config.categories[i].enabled;
            cat["volume"]    = round4(config.categories[i].volume);
            cats[kCategoryKeys[i]] = std::move(cat);
        }
        root["categories"] = std::move(cats);

        root["hotbarPitchBySlot"]      = config.hotbarPitchBySlot;
        root["pitchJitter"]            = round4(config.pitchJitter);
        root["typingMinIntervalMs"]    = config.typingMinIntervalMs;
        root["inventoryMinIntervalMs"] = config.inventoryMinIntervalMs;

        return root.dump(4) + "\n";
    } catch (...) {
        return std::string("{\n    \"version\": 1\n}\n");
    }
}

// ---------------------------------------------------------------------------------------------
// Item classification
// ---------------------------------------------------------------------------------------------

ItemKind classifyItem(std::string_view itemId) {
    if (itemId.empty()) return ItemKind::Generic;
    try {
        return kindOfName(stripNamespace(itemId));
    } catch (...) {
        return ItemKind::Generic;
    }
}

// ---------------------------------------------------------------------------------------------
// Planner
// ---------------------------------------------------------------------------------------------

SoundPlanner::SoundPlanner(Config config) : mConfig(std::move(config)) {}

void SoundPlanner::setConfig(Config const& config) { mConfig = config; }

std::optional<SoundRequest> SoundPlanner::plan(UiEvent event, EventContext const& ctx, std::uint64_t nowMs) {
    if (!mConfig.enabled) return std::nullopt;
    if (event == UiEvent::Count) return std::nullopt;

    Category const cat = categoryOf(event);
    if (cat == Category::Count) return std::nullopt;

    CategoryConfig const& cc = mConfig.at(cat);
    if (!cc.enabled) return std::nullopt;

    float const categoryScale = cc.volume * mConfig.masterVolume;
    if (!(categoryScale > 0.0f) || !std::isfinite(categoryScale)) return std::nullopt;

    // Per-category rate limit on the caller's monotonic clock. Inventory and Drop both use
    // inventoryMinIntervalMs but on separate clocks: a take and a drop in one click are two
    // intentional actions and must not mute each other.
    int const  limit = rateLimitFor(cat, mConfig);
    auto const ci    = static_cast<std::size_t>(cat);
    if (limit > 0 && mHasLast[ci] && nowMs < mLastMs[ci] + static_cast<std::uint64_t>(limit)) {
        return std::nullopt;
    }

    ItemKind const kind = classifyItem(ctx.itemId);

    SoundProfile profile{};
    switch (event) {
    case UiEvent::HotbarSelect:
    {
        float const slotPitch = mConfig.hotbarPitchBySlot ? pitchForHotbarSlot(ctx.slot) : 1.0f;
        if (auto item = fromItem(ctx.itemId, slotPitch)) {
            profile      = *item;
            profile.base = profile.base * 0.8f;
        } else {
            profile = {"random.click", 0.25f, slotPitch};
        }
        break;
    }
    case UiEvent::InventoryOpen: profile = {"random.pop2", 0.30f, 1.00f}; break;
    case UiEvent::InventoryClose: profile = {"random.pop2", 0.30f, 0.90f}; break;
    // Chests, barrels and shulker boxes already sound in vanilla; the mod only reports the others.
    case UiEvent::ContainerOpen: profile = {"random.pop2", 0.30f, 1.10f}; break;
    case UiEvent::ContainerClose: profile = {"random.pop2", 0.30f, 0.95f}; break;
    case UiEvent::SlotPickup:
        profile = fromItem(ctx.itemId, 1.08f).value_or(pickupProfileFor(kind));
        break;
    case UiEvent::SlotPlace:
        profile = fromItem(ctx.itemId, 0.95f).value_or(placeProfileFor(kind));
        break;
    case UiEvent::SlotQuickMove: {
        profile       = fromItem(ctx.itemId, 1.0f).value_or(placeProfileFor(kind));
        profile.pitch = profile.pitch + 0.08f;
        profile.base  = std::min(profile.base, 0.32f);
        break;
    }
    case UiEvent::ItemDrop: profile = fromItem(ctx.itemId, 0.85f).value_or(SoundProfile{"random.pop", 0.28f, 0.85f}); break;
    case UiEvent::OffhandSwap:
        profile = fromItem(ctx.itemId, 1.1f).value_or(SoundProfile{"random.pop2", 0.28f, 1.35f});
        break;
    case UiEvent::ChatOpen: profile = {"random.pop", 0.25f, 1.00f}; break;
    case UiEvent::ChatClose: profile = {"random.pop", 0.25f, 0.90f}; break;
    case UiEvent::KeyTyped: profile = {"random.click", 0.18f, 1.60f}; break;
    case UiEvent::Backspace: profile = {"random.click", 0.18f, 1.35f}; break;
    case UiEvent::MessageSent: profile = {"random.orb", 0.35f, 1.20f}; break;
    case UiEvent::EffectAdded: profile = {"random.levelup", 0.30f, 1.20f}; break;
    case UiEvent::EffectRemoved: profile = {"note.chime", 0.24f, 0.80f}; break;
    case UiEvent::Count:
    default: return std::nullopt;
    }

    float const pitch = std::clamp(profile.pitch + jitterFromSeed(ctx.seed, mConfig.pitchJitter), 0.5f, 2.0f);
    float const volume = profile.base * categoryScale;
    if (!(volume > 0.0f) || !std::isfinite(volume)) return std::nullopt;

    // Only consume a rate-limit slot when a sound is actually emitted.
    mLastMs[ci]  = nowMs;
    mHasLast[ci] = true;

    return SoundRequest{std::string(profile.name), volume, pitch};
}

std::array<std::string_view, 256> const& SoundPlanner::knownSoundNames(std::size_t* count) {
    // Every name plan() can return: the fixed per-event sounds, the per-kind fallbacks and every
    // per-item sound. Trailing slots stay empty.
    static std::size_t n = 0;
    static std::array<std::string_view, 256> const names = [] {
        std::set<std::string_view> all{"random.click", "random.pop", "random.pop2", "random.orb",
                                       "random.levelup", "note.chime"};
        for (int k = 0; k < static_cast<int>(ItemKind::Count); ++k) {
            all.insert(pickupProfileFor(static_cast<ItemKind>(k)).name);
            all.insert(placeProfileFor(static_cast<ItemKind>(k)).name);
        }
        for (auto const name : itemSoundNames()) all.insert(name);
        std::array<std::string_view, 256> out{};
        for (auto const name : all) {
            if (n < out.size()) out[n++] = name;
        }
        return out;
    }();
    if (count) *count = n;
    return names;
}

} // namespace sounds
