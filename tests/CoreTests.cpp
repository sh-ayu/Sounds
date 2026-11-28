// Standalone tests for the Sounds core (no LeviLamina, no framework).
// Build: see tests/run_tests.ps1. Returns 0 on success, 1 on any failure.

#include "../src/core/SoundsCore.hpp"

#include <cmath>
#include <cstdio>
#include <cstring>
#include <initializer_list>
#include <set>
#include <string>
#include <string_view>
#include <vector>

namespace {

int gChecks = 0;
int gFailed = 0;

#define CHECK(cond)                                                                                                    \
    do {                                                                                                               \
        ++gChecks;                                                                                                     \
        if (!(cond)) {                                                                                                 \
            ++gFailed;                                                                                                 \
            std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);                                                \
        }                                                                                                              \
    } while (0)

#define CHECK_EQ(a, b)                                                                                                 \
    do {                                                                                                               \
        ++gChecks;                                                                                                     \
        auto const _va = (a);                                                                                          \
        auto const _vb = (b);                                                                                          \
        if (!(_va == _vb)) {                                                                                           \
            ++gFailed;                                                                                                 \
            std::printf("FAIL %s:%d  %s == %s\n", __FILE__, __LINE__, #a, #b);                                         \
        }                                                                                                              \
    } while (0)

#define CHECK_NEAR(a, b, eps)                                                                                          \
    do {                                                                                                               \
        ++gChecks;                                                                                                     \
        double const _va = static_cast<double>(a);                                                                     \
        double const _vb = static_cast<double>(b);                                                                     \
        if (!(std::fabs(_va - _vb) <= static_cast<double>(eps))) {                                                     \
            ++gFailed;                                                                                                 \
            std::printf("FAIL %s:%d  %s (~%f) == %s (~%f)\n", __FILE__, __LINE__, #a, _va, #b, _vb);                   \
        }                                                                                                              \
    } while (0)

using sounds::Category;
using sounds::Config;
using sounds::EventContext;
using sounds::ItemKind;
using sounds::SoundPlanner;
using sounds::UiEvent;

void testDefaults() {
    Config c{};
    CHECK(c.version == 1);
    CHECK(c.enabled);
    CHECK_NEAR(c.masterVolume, 1.0f, 1e-6);
    CHECK(c.hotbarPitchBySlot);
    CHECK_NEAR(c.pitchJitter, 0.05f, 1e-6);
    CHECK_EQ(c.typingMinIntervalMs, 35);
    CHECK_EQ(c.inventoryMinIntervalMs, 40);
    for (std::size_t i = 0; i < static_cast<std::size_t>(Category::Count); ++i) {
        CHECK(c.categories[i].enabled);
        CHECK_NEAR(c.categories[i].volume, 1.0f, 1e-6);
    }
}

void testMalformedJson() {
    std::string err = "unset";
    Config      c   = sounds::parseConfig("", &err);
    CHECK(err != "unset");
    CHECK(c.enabled);

    err.clear();
    c = sounds::parseConfig("{ this is not json ", &err);
    CHECK(!err.empty());
    CHECK_EQ(c.version, 1);
    CHECK_NEAR(c.masterVolume, 1.0f, 1e-6);

    err.clear();
    c = sounds::parseConfig("[1,2,3]", &err);
    CHECK(!err.empty());

    err.clear();
    c = sounds::parseConfig("null", &err);
    CHECK(!err.empty());

    // Wrong types for every key: keep defaults, never throw.
    err.clear();
    c = sounds::parseConfig(R"({
        "version": "one", "enabled": "yes", "masterVolume": "loud",
        "hotbarPitchBySlot": 1, "pitchJitter": null,
        "typingMinIntervalMs": "a", "inventoryMinIntervalMs": [],
        "categories": 42
    })",
                            &err);
    CHECK_EQ(c.version, 1);
    CHECK(c.enabled);
    CHECK_NEAR(c.masterVolume, 1.0f, 1e-6);
    CHECK(c.hotbarPitchBySlot);
    CHECK_NEAR(c.pitchJitter, 0.05f, 1e-6);
    CHECK_EQ(c.typingMinIntervalMs, 35);
    CHECK_EQ(c.inventoryMinIntervalMs, 40);
    CHECK(c.at(Category::Hotbar).enabled);

    // A single broken category keeps the others' values, without throwing.
    c = sounds::parseConfig(R"({"categories": {"hotbar": "off", "chat": {"enabled": false, "volume": 0.5}}})");
    CHECK(c.at(Category::Hotbar).enabled);
    CHECK(!c.at(Category::Chat).enabled);
    CHECK_NEAR(c.at(Category::Chat).volume, 0.5f, 1e-6);
}

void testPartialAndUnknownKeys() {
    std::string err = "unset";
    Config c = sounds::parseConfig(R"({
        "enabled": false,
        "categories": {"typing": {"volume": 0.25}},
        "someFutureKey": {"nested": [1, 2, 3]}
    })",
                                   &err);
    CHECK(err == "unset" || err.empty()); // unknown keys are fine
    CHECK(!c.enabled);
    CHECK_NEAR(c.at(Category::Typing).volume, 0.25f, 1e-6);
    CHECK(c.at(Category::Typing).enabled);
    CHECK_NEAR(c.at(Category::Hotbar).volume, 1.0f, 1e-6);
    CHECK_NEAR(c.masterVolume, 1.0f, 1e-6);

    // No error pointer at all must also be safe.
    c = sounds::parseConfig("garbage");
    CHECK_EQ(c.version, 1);
}

void testClamping() {
    Config c = sounds::parseConfig(R"({
        "version": 0,
        "masterVolume": 99,
        "pitchJitter": 5.0,
        "typingMinIntervalMs": 99999,
        "inventoryMinIntervalMs": -20,
        "categories": {
            "hotbar": {"volume": -3},
            "screen": {"volume": 100},
            "chat": {"volume": 2}
        }
    })");
    CHECK_EQ(c.version, 1);
    CHECK_NEAR(c.masterVolume, 2.0f, 1e-6);
    CHECK_NEAR(c.pitchJitter, 0.2f, 1e-6);
    CHECK_EQ(c.typingMinIntervalMs, 1000);
    CHECK_EQ(c.inventoryMinIntervalMs, 0);
    CHECK_NEAR(c.at(Category::Hotbar).volume, 0.0f, 1e-6);
    CHECK_NEAR(c.at(Category::Screen).volume, 2.0f, 1e-6);
    CHECK_NEAR(c.at(Category::Chat).volume, 2.0f, 1e-6);

    c = sounds::parseConfig(R"({"masterVolume": -1, "pitchJitter": -1, "typingMinIntervalMs": -5})");
    CHECK_NEAR(c.masterVolume, 0.0f, 1e-6);
    CHECK_NEAR(c.pitchJitter, 0.0f, 1e-6);
    CHECK_EQ(c.typingMinIntervalMs, 0);
}

void testRoundTrip() {
    Config orig{};
    orig.enabled                 = false;
    orig.masterVolume            = 1.35f;
    orig.hotbarPitchBySlot       = false;
    orig.pitchJitter             = 0.2f;
    orig.typingMinIntervalMs     = 10;
    orig.inventoryMinIntervalMs  = 0;
    orig.at(Category::Hotbar)    = {false, 0.5f};
    orig.at(Category::Chat)      = {true, 1.75f};
    orig.at(Category::Effects)   = {false, 0.0f};

    std::string text = sounds::serializeConfig(orig);
    CHECK(!text.empty());
    CHECK(text.back() == '\n');
    CHECK(text.find("    \"version\": 1") != std::string::npos); // 4-space indent

    std::string err = "unset";
    Config      back = sounds::parseConfig(text, &err);
    CHECK(err == "unset" || err.empty());
    CHECK_EQ(back.version, orig.version);
    CHECK_EQ(back.enabled, orig.enabled);
    CHECK_NEAR(back.masterVolume, orig.masterVolume, 1e-3);
    CHECK_EQ(back.hotbarPitchBySlot, orig.hotbarPitchBySlot);
    CHECK_NEAR(back.pitchJitter, orig.pitchJitter, 1e-4);
    CHECK_EQ(back.typingMinIntervalMs, orig.typingMinIntervalMs);
    CHECK_EQ(back.inventoryMinIntervalMs, orig.inventoryMinIntervalMs);
    for (std::size_t i = 0; i < static_cast<std::size_t>(Category::Count); ++i) {
        CHECK_EQ(back.categories[i].enabled, orig.categories[i].enabled);
        CHECK_NEAR(back.categories[i].volume, orig.categories[i].volume, 1e-4);
    }

    // Serialised defaults contain every documented key.
    std::string def = sounds::serializeConfig(Config{});
    for (char const* key : {"\"version\"", "\"enabled\"", "\"masterVolume\"", "\"categories\"", "\"hotbar\"",
                            "\"screen\"", "\"inventory\"", "\"drop\"", "\"chat\"", "\"typing\"", "\"effects\"",
                            "\"hotbarPitchBySlot\"", "\"pitchJitter\"", "\"typingMinIntervalMs\"",
                            "\"inventoryMinIntervalMs\""}) {
        CHECK(def.find(key) != std::string::npos);
    }
    // Serialising the parsed defaults is stable.
    CHECK_EQ(sounds::serializeConfig(sounds::parseConfig(def)), def);
}

struct ItemCase {
    char const* id;
    ItemKind    kind;
};

void testClassify() {
    ItemCase const cases[] = {
        // Tools vs metal: iron_pickaxe is a Tool, not Metal.
        {"minecraft:iron_pickaxe", ItemKind::Tool},
        {"minecraft:diamond_pickaxe", ItemKind::Tool},
        {"minecraft:netherite_axe", ItemKind::Tool},
        {"minecraft:stone_shovel", ItemKind::Tool},
        {"minecraft:golden_hoe", ItemKind::Tool},
        {"minecraft:wooden_sword", ItemKind::Weapon},
        {"minecraft:diamond_sword", ItemKind::Weapon},
        {"minecraft:netherite_axe", ItemKind::Tool}, // axes are tools; `_sword`/`_spear` are weapons
        {"minecraft:mace", ItemKind::Weapon},
        {"minecraft:bow", ItemKind::Weapon},
        {"minecraft:crossbow", ItemKind::Weapon},
        {"minecraft:trident", ItemKind::Weapon},
        {"minecraft:shears", ItemKind::Tool},
        {"minecraft:flint_and_steel", ItemKind::Tool},
        {"minecraft:fishing_rod", ItemKind::Tool},
        // Armor
        {"minecraft:diamond_helmet", ItemKind::Armor},
        {"minecraft:netherite_chestplate", ItemKind::Armor},
        {"minecraft:leather_leggings", ItemKind::Armor},
        {"minecraft:iron_boots", ItemKind::Armor},
        {"minecraft:elytra", ItemKind::Armor},
        {"minecraft:shield", ItemKind::Armor},
        // Potions (glass_bottle is a Potion, not Glass)
        {"minecraft:glass_bottle", ItemKind::Potion},
        {"minecraft:honey_bottle", ItemKind::Potion},
        {"minecraft:potion", ItemKind::Potion},
        {"minecraft:splash_potion", ItemKind::Potion},
        {"minecraft:dragon_breath", ItemKind::Potion},
        // Buckets
        {"minecraft:water_bucket", ItemKind::Bucket},
        {"minecraft:lava_bucket", ItemKind::Bucket},
        {"minecraft:bucket", ItemKind::Bucket},
        // Paper
        {"minecraft:paper", ItemKind::Paper},
        {"minecraft:book", ItemKind::Paper},
        {"minecraft:writable_book", ItemKind::Paper},
        {"minecraft:written_book", ItemKind::Paper},
        {"minecraft:map", ItemKind::Paper},
        {"minecraft:filled_map", ItemKind::Paper},
        {"minecraft:music_disc_mall", ItemKind::Paper},
        // Food
        {"minecraft:apple", ItemKind::Food},
        {"minecraft:golden_apple", ItemKind::Food},
        {"minecraft:bread", ItemKind::Food},
        {"minecraft:cooked_beef", ItemKind::Food},
        {"minecraft:cooked_salmon", ItemKind::Food},
        {"minecraft:honeycomb", ItemKind::Paper},
        // Metals
        {"minecraft:iron_ingot", ItemKind::Metal},
        {"minecraft:gold_ingot", ItemKind::Metal},
        {"minecraft:netherite_ingot", ItemKind::Metal},
        {"minecraft:copper_ingot", ItemKind::Metal},
        {"minecraft:iron_block", ItemKind::Metal},
        {"minecraft:gold_block", ItemKind::Metal},
        {"minecraft:iron_nugget", ItemKind::Metal},
        {"minecraft:chain", ItemKind::Metal},
        {"minecraft:anvil", ItemKind::Metal},
        // Gems (golden_apple must not read as Metal via "gold")
        {"minecraft:diamond", ItemKind::Gem},
        {"minecraft:emerald", ItemKind::Gem},
        {"minecraft:lapis_lazuli", ItemKind::Gem},
        {"minecraft:diamond_block", ItemKind::Gem},
        {"minecraft:amethyst_shard", ItemKind::Gem},
        {"minecraft:coal", ItemKind::Gem},
        // Glass
        {"minecraft:glass", ItemKind::Glass},
        {"minecraft:glass_pane", ItemKind::Glass},
        {"minecraft:white_stained_glass", ItemKind::Glass},
        {"minecraft:light_blue_stained_glass_pane", ItemKind::Glass},
        // Wool
        {"minecraft:white_wool", ItemKind::Wool},
        {"minecraft:red_carpet", ItemKind::Wool},
        {"minecraft:blue_bed", ItemKind::Wool},
        {"minecraft:black_banner", ItemKind::Wool},
        // Dirt
        {"minecraft:dirt", ItemKind::Dirt},
        {"minecraft:grass_block", ItemKind::Dirt},
        {"minecraft:gravel", ItemKind::Dirt},
        {"minecraft:sand", ItemKind::Dirt},
        {"minecraft:clay_ball", ItemKind::Dirt},
        {"minecraft:mud", ItemKind::Dirt},
        {"minecraft:snowball", ItemKind::Dirt},
        // Stone
        {"minecraft:stone", ItemKind::Stone},
        {"minecraft:cobblestone", ItemKind::Stone},
        {"minecraft:stone_bricks", ItemKind::Stone},
        {"minecraft:deepslate_bricks", ItemKind::Stone},
        {"minecraft:red_sandstone", ItemKind::Stone},
        {"minecraft:terracotta", ItemKind::Stone},
        {"minecraft:white_terracotta", ItemKind::Stone},
        {"minecraft:obsidian", ItemKind::Stone},
        {"minecraft:oak_stairs", ItemKind::Generic},
        {"minecraft:white_concrete", ItemKind::Stone},
        {"minecraft:white_concrete_powder", ItemKind::Dirt},
        {"minecraft:diamond_ore", ItemKind::Gem},
        {"minecraft:deepslate_diamond_ore", ItemKind::Gem},
        {"minecraft:gold_ore", ItemKind::Gem},
        {"minecraft:birch_log", ItemKind::Plant},
        /// non-vanilla misc goods fall back to Generic so they sound like carried loot
        {"myserver:crystal", ItemKind::Generic},
        {"myserver:tokyo_key", ItemKind::Generic},
        // Wood
        {"minecraft:oak_planks", ItemKind::Plant}, // `_planks`/`_log` share the plant family suffixes
        {"minecraft:oak_log", ItemKind::Plant},
        {"minecraft:oak_boat", ItemKind::Wood},
        {"minecraft:cherry_chest_boat", ItemKind::Wood},
        {"minecraft:crafting_table", ItemKind::Wood},
        {"minecraft:chest", ItemKind::Wood},
        {"minecraft:barrel", ItemKind::Wood},
        // Plant
        {"minecraft:oak_sapling", ItemKind::Plant},
        {"minecraft:dandelion", ItemKind::Plant},
        {"minecraft:wheat_seeds", ItemKind::Plant},
        {"minecraft:oak_leaves", ItemKind::Plant},
        // Unknown / empty
        {"minecraft:bedrock", ItemKind::Generic},
        {"minecraft:stick", ItemKind::Plant},
        {"various_concrete", ItemKind::Stone},   // non-namespaced ids still classify by name rules
        {"", ItemKind::Generic},
        // Namespace stripping: with and without "minecraft:" must agree.
        {"iron_pickaxe", ItemKind::Tool},
        {"diamond", ItemKind::Gem},
        {"game:iron_ingot", ItemKind::Metal},
    };
    for (auto const& tc : cases) {
        ItemKind got = sounds::classifyItem(tc.id);
        ++gChecks;
        if (got != tc.kind) {
            ++gFailed;
            std::printf("FAIL classifyItem(\"%s\") = %d, expected %d\n", tc.id, static_cast<int>(got),
                        static_cast<int>(tc.kind));
        }
    }

    // Wooden tools are tools, never wood.
    CHECK(sounds::classifyItem("minecraft:wooden_pickaxe") == ItemKind::Tool);
    // Everything classifies without throwing, even junk.
    for (char const* junk : {"::", ":", "minecraft:", "a_b_c_d_e", "minecraft:_____"}) {
        (void)sounds::classifyItem(junk);
    }
}

void testPlannerDisabled() {
    Config c{};
    c.enabled = false;
    SoundPlanner p(c);
    EventContext ctx{0, "minecraft:dirt", 1};
    for (int e = 0; e < static_cast<int>(UiEvent::Count); ++e) {
        CHECK(!p.plan(static_cast<UiEvent>(e), ctx, 1000).has_value());
    }

    // Category disabled (each on its own planner: enabling/disabling is not a test of throttling).
    Config c2{};
    c2.at(Category::Chat).enabled = false;
    CHECK(!SoundPlanner(c2).plan(UiEvent::ChatOpen, {}, 0).has_value());
    CHECK(SoundPlanner(Config{}).plan(UiEvent::ChatClose, {}, 0).has_value());

    // Volume 0 at master or category level.
    Config c3{};
    c3.masterVolume = 0.0f;
    CHECK(!SoundPlanner(c3).plan(UiEvent::HotbarSelect, {}, 0).has_value());
    Config c4{};
    c4.at(Category::Hotbar).volume = 0.0f;
    CHECK(!SoundPlanner(c4).plan(UiEvent::HotbarSelect, {}, 0).has_value());

    // Count is not an event.
    CHECK(!SoundPlanner(Config{}).plan(UiEvent::Count, {}, 0).has_value());
}

void testRateLimits() {
    {
        // Hotbar: 25 ms.
        SoundPlanner p{};
        CHECK(p.plan(UiEvent::HotbarSelect, {0, {}, 0}, 100).has_value());
        CHECK(!p.plan(UiEvent::HotbarSelect, {1, {}, 0}, 124).has_value());
        CHECK(p.plan(UiEvent::HotbarSelect, {1, {}, 0}, 125).has_value());
        // Rate limit is per category: a screen event is independent of the hotbar.
        CHECK(p.plan(UiEvent::InventoryOpen, {}, 125).has_value());
        // --- Drop is limited by "inventoryMinIntervalMs", but on its OWN clock: a pick-up and a
        // --- drop in the same frame are both intentional actions, so they must not mute each other.
        // Inventory and Drop each rate-limit with inventoryMinIntervalMs (40).
        SoundPlanner slot{};
        CHECK(slot.plan(UiEvent::SlotPickup, {0, "minecraft:dirt", 0}, 0).has_value());
        CHECK(!slot.plan(UiEvent::SlotPickup, {0, "minecraft:dirt", 0}, 39).has_value());
        CHECK(slot.plan(UiEvent::SlotPickup, {0, "minecraft:dirt", 0}, 40).has_value());
        CHECK(slot.plan(UiEvent::ItemDrop, {0, "minecraft:dirt", 0}, 45).has_value()); // drop: own clock
        CHECK(!slot.plan(UiEvent::ItemDrop, {0, "minecraft:dirt", 0}, 84).has_value());
        CHECK(slot.plan(UiEvent::ItemDrop, {0, "minecraft:dirt", 0}, 85).has_value());
        // A different inventory action shares the Inventory clock.
        CHECK(slot.plan(UiEvent::SlotQuickMove, {0, "minecraft:dirt", 0}, 120).has_value());
        CHECK(!slot.plan(UiEvent::SlotPlace, {0, "minecraft:dirt", 0}, 159).has_value());
        CHECK(slot.plan(UiEvent::SlotPlace, {0, "minecraft:dirt", 0}, 160).has_value());

        // --- A screen event is independent of the hotbar; typing has its own 35 ms window.
        CHECK(p.plan(UiEvent::InventoryOpen, {}, 125).has_value());
        // Typing: 35 ms, unlimited categories accept every event.
        CHECK(p.plan(UiEvent::KeyTyped, {}, 10).has_value());
        CHECK(!p.plan(UiEvent::KeyTyped, {}, 44).has_value());
        CHECK(p.plan(UiEvent::KeyTyped, {}, 45).has_value());
        CHECK(p.plan(UiEvent::ChatOpen, {}, 46).has_value());
        CHECK(p.plan(UiEvent::ChatClose, {}, 46).has_value());
        CHECK(p.plan(UiEvent::EffectAdded, {}, 46).has_value());
        CHECK(p.plan(UiEvent::EffectRemoved, {}, 46).has_value());
    }
    {
        // Configurable intervals; 0 disables that category's limit.
        Config c{};
        c.typingMinIntervalMs    = 0;
        c.inventoryMinIntervalMs = 0;
        SoundPlanner p(c);
        CHECK(p.plan(UiEvent::KeyTyped, {}, 0).has_value());
        CHECK(p.plan(UiEvent::KeyTyped, {}, 0).has_value());
        CHECK(p.plan(UiEvent::SlotPickup, {}, 0).has_value());
        CHECK(p.plan(UiEvent::ItemDrop, {}, 0).has_value());

        Config c2{};
        c2.inventoryMinIntervalMs = 200;
        SoundPlanner p2(c2);
        CHECK(p2.plan(UiEvent::SlotPickup, {}, 0).has_value());
        CHECK(!p2.plan(UiEvent::SlotPlace, {0, {}, 0}, 199).has_value());
        CHECK(p2.plan(UiEvent::SlotPlace, {0, {}, 0}, 200).has_value());
    }
    {
        // A rejected (muted) attempt must not refresh the window.
        Config c{};
        c.at(Category::Hotbar).volume = 0.0f;
        SoundPlanner p(c);
        CHECK(!p.plan(UiEvent::HotbarSelect, {0, {}, 0}, 0).has_value());
        p.setConfig(Config{});
        CHECK(p.plan(UiEvent::HotbarSelect, {0, {}, 0}, 0).has_value());
    }
}

void testVolumeMath() {
    Config c{};
    c.masterVolume               = 1.5f;
    c.at(Category::Hotbar).volume = 0.5f;
    SoundPlanner p(c);
    auto r = p.plan(UiEvent::HotbarSelect, {0, {}, 0}, 0);
    CHECK(r.has_value());
    if (r) {
        CHECK_EQ(r->name, std::string("random.click"));
        CHECK_NEAR(r->volume, 0.25f * 1.5f * 0.5f, 1e-5); // base * master * category
        CHECK(r->pitch >= 0.5f && r->pitch <= 2.0f);
    }

    // Every emitted volume stays in a quiet UI range at default config.
    SoundPlanner q{};
    for (int e = 0; e < static_cast<int>(UiEvent::Count); ++e) {
        for (char const* item : {"minecraft:dirt", "minecraft:diamond", "minecraft:iron_ingot", ""}) {
            auto s = q.plan(static_cast<UiEvent>(e), {0, item, 7}, 0);
            if (s) {
                CHECK(s->volume > 0.0f);
                CHECK(s->volume <= 0.5f + 1e-5f);
                CHECK(s->pitch >= 0.5f && s->pitch <= 2.0f);
            }
        }
    }

    // Different item kinds produce different pickup sounds.
    SoundPlanner r3{};
    auto        wood  = r3.plan(UiEvent::SlotPickup, {0, "minecraft:oak_log", 0}, 0);
    auto        stone = r3.plan(UiEvent::SlotPickup, {0, "minecraft:cobblestone", 0}, 100);
    CHECK(wood.has_value());
    CHECK(stone.has_value());
    if (wood && stone) CHECK(wood->name != stone->name);

    // Every item uses its own sound: blocks their vanilla placement sound, other items a matching one.
    for (auto event : {UiEvent::SlotPickup, UiEvent::SlotPlace, UiEvent::SlotQuickMove, UiEvent::ItemDrop}) {
        struct Case {
            char const* id;
            char const* sound;
        };
        for (auto const& c : std::initializer_list<Case>{{"minecraft:diamond", "place.amethyst_block"},
                                                         {"minecraft:oak_planks", "place.wood"},
                                                         {"minecraft:oak_boat", "place.wood"},
                                                         {"minecraft:white_wool", "place.cloth"},
                                                         {"minecraft:sand", "place.sand"},
                                                         {"minecraft:diamond_ore", "place.stone"},
                                                         {"minecraft:iron_chestplate", "armor.equip_iron"},
                                                         {"minecraft:golden_boots", "armor.equip_gold"},
                                                         {"minecraft:water_bucket", "bucket.fill_water"},
                                                         {"minecraft:potion", "bottle.fill"},
                                                         {"minecraft:enchanted_book", "item.book.page_turn"},
                                                         {"minecraft:cooked_beef", "random.eat"},
                                                         {"minecraft:iron_ingot", "place.iron"},
                                                         {"minecraft:string", "place.cloth"},
                                                         {"minecraft:egg", "mob.chicken.plop"},
                                                         {"minecraft:fishing_rod", "random.bow"},
                                                         {"minecraft:ender_pearl", "mob.endermen.portal"},
                                                         {"minecraft:experience_bottle", "random.orb"},
                                                         {"minecraft:wind_charge", "wind_charge.burst"},
                                                         {"minecraft:shears", "mob.sheep.shear"},
                                                         {"minecraft:chicken_spawn_egg", "random.pop"},
                                                         {"minecraft:iron_golem_spawn_egg", "random.pop"},
                                                         {"minecraft:rabbit_hide", "place.cloth"},
                                                         {"minecraft:music_disc_lava_chicken", "place.stone"},
                                                         {"minecraft:diamond_block", "place.iron"},
                                                         {"minecraft:diamond_sword", "place.amethyst_block"},
                                                         {"minecraft:diamond_helmet", "armor.equip_diamond"},
                                                         {"minecraft:item.cake", "place.cloth"},
                                                         {"example:unclassified", "random.pop2"}}) {
            auto r = SoundPlanner{}.plan(event, {0, c.id, 0}, 0);
            CHECK(r.has_value());
            if (r && r->name != c.sound) {
                ++gFailed;
                std::printf("FAIL item sound %s for event %d = %s, expected %s\n", c.id, static_cast<int>(event),
                            r->name.c_str(), c.sound);
            }
            ++gChecks;
        }
    }

    // Without an item id the per-event fallback is used.
    auto drop = SoundPlanner{}.plan(UiEvent::ItemDrop, {0, {}, 0}, 0);
    CHECK(drop.has_value());
    if (drop) CHECK_EQ(drop->name, std::string("random.pop"));
}

void testHotbarPitch() {
    // Monotonic non-decreasing pitch across slots 0..8, no jitter.
    Config c{};
    c.pitchJitter = 0.0f;
    float prev = -1.0f;
    for (int slot = 0; slot < 9; ++slot) {
        float pitch = -1.0f;
        {
            SoundPlanner p(c);
            auto         r = p.plan(UiEvent::HotbarSelect, {slot, {}, 0}, 0);
            CHECK(r.has_value());
            if (!r) continue;
            pitch = r->pitch;
        }
        CHECK(pitch > prev);
        prev = pitch;
        if (slot > 0) {
            // Strict rise: 0.05 per slot.
            float expected = 1.0f + 0.05f * static_cast<float>(slot);
            CHECK_NEAR(pitch, expected, 1e-5);
        }
    }

    // Disabled hotbar pitch keeps a flat pitch.
    Config flat{};
    flat.hotbarPitchBySlot = false;
    flat.pitchJitter       = 0.0f;
    SoundPlanner pf(flat);
    auto        a = pf.plan(UiEvent::HotbarSelect, {0, {}, 0}, 0);
    auto        b = pf.plan(UiEvent::HotbarSelect, {8, {}, 0}, 100);
    CHECK(a && b);
    if (a && b) CHECK_NEAR(a->pitch, b->pitch, 1e-6);

    // Out-of-range slots are clamped, not crashing.
    CHECK(SoundPlanner(c).plan(UiEvent::HotbarSelect, {-5, {}, 0}, 0).has_value());
    CHECK(SoundPlanner(c).plan(UiEvent::HotbarSelect, {99, {}, 0}, 0).has_value());
}

void testJitter() {
    Config c{};
    c.pitchJitter = 0.2f;
    EventContext ctx{0, {}, 12345};
    auto         a = SoundPlanner(c).plan(UiEvent::InventoryOpen, ctx, 0);
    auto         b = SoundPlanner(c).plan(UiEvent::InventoryOpen, ctx, 0);
    CHECK(a && b);
    if (a && b) {
        // Deterministic for the same seed...
        CHECK_NEAR(a->pitch, b->pitch, 1e-9);
        // ...and within +/- pitchJitter of the base (1.0).
        CHECK(a->pitch >= 1.0f - 0.2f && a->pitch <= 1.0f + 0.2f);
    }

    // Different seeds vary.
    c.pitchJitter = 0.2f;
    std::set<float> pitches;
    for (std::uint32_t seed = 0; seed < 64; ++seed) {
        auto r = SoundPlanner(c).plan(UiEvent::InventoryOpen, {0, {}, seed}, 0);
        if (r) pitches.insert(r->pitch);
    }
    CHECK(pitches.size() > 16);

    // Zero jitter is exactly the base pitch.
    Config z{};
    z.pitchJitter = 0.0f;
    auto r        = SoundPlanner(z).plan(UiEvent::InventoryOpen, {0, {}, 999}, 0);
    CHECK(r.has_value());
    if (r) CHECK_NEAR(r->pitch, 1.0f, 1e-6);
}

void testKnownSoundNames() {
    std::size_t                count = 0;
    auto const&                names = SoundPlanner::knownSoundNames(&count);
    CHECK(count > 0);
    CHECK(count <= names.size());

    std::set<std::string_view> unique;
    for (std::size_t i = 0; i < count; ++i) {
        CHECK(!names[i].empty());
        unique.insert(names[i]);
    }
    CHECK_EQ(unique.size(), count); // all unique
    // The tail beyond `count` must stay empty so callers iterating the full array never see junk.
    for (std::size_t i = count; i < names.size(); ++i) CHECK(names[i].empty());

    // Every plan() output is in the known list, across all events, kinds and configs.
    auto isKnown = [&](std::string_view n) { return unique.count(n) != 0; };
    char const* const items[] = {"minecraft:oak_log",      "minecraft:cobblestone", "minecraft:iron_ingot",
                                 "minecraft:diamond",      "minecraft:glass",       "minecraft:white_wool",
                                 "minecraft:dirt",         "minecraft:dandelion",   "minecraft:iron_pickaxe",
                                 "minecraft:diamond_sword","minecraft:diamond_helmet", "minecraft:apple",
                                 "minecraft:glass_bottle", "minecraft:paper",       "minecraft:water_bucket",
                                 "minecraft:bedrock",      ""};
    SoundPlanner p{};
    for (int e = 0; e < static_cast<int>(UiEvent::Count); ++e) {
        for (int slot = -1; slot <= 8; slot += 9) {
            for (char const* item : items) {
                auto r = p.plan(static_cast<UiEvent>(e), {slot, item, 3}, 0);
                if (!r) continue;
                ++gChecks;
                if (!isKnown(r->name)) {
                    ++gFailed;
                    std::printf("FAIL plan() emitted unknown sound \"%s\"\n", r->name.c_str());
                }
            }
        }
    }

    // Config-independent: same names with non-default volumes.
    Config alt{};
    alt.at(Category::Hotbar).volume = 2.0f;
    alt.masterVolume                = 0.5f;
    SoundPlanner pa(alt);
    for (int e = 0; e < static_cast<int>(UiEvent::Count); ++e) {
        auto r = pa.plan(static_cast<UiEvent>(e), {3, "minecraft:dirt", 9}, 0);
        if (r) CHECK(isKnown(r->name));
    }

    // The ones the task explicitly called out are present.
    for (char const* expected : {"random.click", "random.pop", "random.orb",
                                 "random.levelup", "armor.equip_generic", "dig.wood", "dig.stone", "dig.gravel",
                                 "dig.grass", "dig.cloth", "random.glass", "bucket.fill_water", "item.book.page_turn"}) {
        ++gChecks;
        if (!unique.count(expected)) {
            ++gFailed;
            std::printf("FAIL knownSoundNames() is missing \"%s\"\n", expected);
        }
    }
}

void testCategoryMapping() {
    CHECK_EQ(sounds::categoryOf(UiEvent::HotbarSelect), Category::Hotbar);
    CHECK_EQ(sounds::categoryOf(UiEvent::InventoryOpen), Category::Screen);
    CHECK_EQ(sounds::categoryOf(UiEvent::ContainerOpen), Category::Screen);
    CHECK_EQ(sounds::categoryOf(UiEvent::SlotPickup), Category::Inventory);
    CHECK_EQ(sounds::categoryOf(UiEvent::OffhandSwap), Category::Inventory);
    CHECK_EQ(sounds::categoryOf(UiEvent::ItemDrop), Category::Drop);
    CHECK_EQ(sounds::categoryOf(UiEvent::ChatOpen), Category::Chat);
    CHECK_EQ(sounds::categoryOf(UiEvent::MessageSent), Category::Chat);
    CHECK_EQ(sounds::categoryOf(UiEvent::KeyTyped), Category::Typing);
    CHECK_EQ(sounds::categoryOf(UiEvent::Backspace), Category::Typing);
    CHECK_EQ(sounds::categoryOf(UiEvent::EffectAdded), Category::Effects);
    CHECK_EQ(sounds::categoryOf(UiEvent::EffectRemoved), Category::Effects);
    CHECK_EQ(sounds::categoryOf(UiEvent::Count), Category::Count);

    CHECK_EQ(sounds::categoryKey(Category::Hotbar), std::string_view("hotbar"));
    CHECK_EQ(sounds::categoryKey(Category::Screen), std::string_view("screen"));
    CHECK_EQ(sounds::categoryKey(Category::Inventory), std::string_view("inventory"));
    CHECK_EQ(sounds::categoryKey(Category::Drop), std::string_view("drop"));
    CHECK_EQ(sounds::categoryKey(Category::Chat), std::string_view("chat"));
    CHECK_EQ(sounds::categoryKey(Category::Typing), std::string_view("typing"));
    CHECK_EQ(sounds::categoryKey(Category::Effects), std::string_view("effects"));
    CHECK_EQ(sounds::categoryKey(Category::Count), std::string_view(""));

    // Every event except Count maps to a real category.
    for (int e = 0; e < static_cast<int>(UiEvent::Count); ++e) {
        CHECK(sounds::categoryOf(static_cast<UiEvent>(e)) != Category::Count);
    }
    for (std::size_t i = 0; i < static_cast<std::size_t>(Category::Count); ++i) {
        CHECK(!sounds::categoryKey(static_cast<Category>(i)).empty());
    }
}

void testSetConfig() {
    SoundPlanner p{};
    CHECK(p.config().enabled);
    Config off{};
    off.enabled = false;
    p.setConfig(off);
    CHECK(!p.config().enabled);
    CHECK(!p.plan(UiEvent::HotbarSelect, {}, 0).has_value());
    p.setConfig(Config{});
    CHECK(p.plan(UiEvent::HotbarSelect, {}, 0).has_value());
}

} // namespace

int main() {
    testDefaults();
    testMalformedJson();
    testPartialAndUnknownKeys();
    testClamping();
    testRoundTrip();
    testClassify();
    testPlannerDisabled();
    testRateLimits();
    testVolumeMath();
    testHotbarPitch();
    testJitter();
    testKnownSoundNames();
    testCategoryMapping();
    testSetConfig();

    std::printf("\n%d checks, %d failed\n", gChecks, gFailed);
    return gFailed == 0 ? 0 : 1;
}
