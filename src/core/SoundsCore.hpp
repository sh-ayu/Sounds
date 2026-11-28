// Sounds for LeviLamina (Minecraft Bedrock client).
// Inspired by the Java Edition mods Sounds (IMB11) and ExtraSounds; no code or assets are copied.
// This file has no LeviLamina dependency so it can be unit-tested standalone.
//
// CONTRACT (commander-owned): keep these signatures. Implementation lives in src/core/*.cpp.

#pragma once

#include <array>
#include <cstddef>
#include <cstdint>
#include <optional>
#include <string>
#include <string_view>

namespace sounds {

enum class Category : std::uint8_t { Hotbar, Screen, Inventory, Drop, Chat, Typing, Effects, Count };

enum class UiEvent : std::uint8_t {
    HotbarSelect,
    InventoryOpen,
    InventoryClose,
    ContainerOpen,
    ContainerClose,
    SlotPickup,
    SlotPlace,
    SlotQuickMove,
    ItemDrop,
    OffhandSwap,
    ChatOpen,
    ChatClose,
    KeyTyped,
    Backspace,
    MessageSent,
    EffectAdded,
    EffectRemoved,
    Count
};

enum class ItemKind : std::uint8_t {
    Generic,
    Wood,
    Stone,
    Metal,   // ingots, nuggets, iron/gold/netherite blocks, chains, anvils
    Gem,     // diamond, emerald, amethyst, quartz, lapis
    Glass,
    Wool,    // wool, carpet, banners, beds
    Dirt,    // dirt, grass, gravel, sand, clay, mud
    Plant,   // saplings, flowers, leaves, seeds, crops
    Tool,    // pickaxe, axe, shovel, hoe, shears, flint_and_steel, fishing_rod
    Weapon,  // sword, bow, crossbow, trident, mace
    Armor,   // helmet, chestplate, leggings, boots, elytra, shield
    Food,
    Potion,  // potions, bottles, honey bottle
    Paper,   // paper, book(s), maps, written books
    Bucket,
    Count
};

struct CategoryConfig {
    bool  enabled = true;
    float volume  = 1.0f; // 0.0 – 2.0
};

struct Config {
    int   version      = 1;
    bool  enabled      = true;
    float masterVolume = 1.0f; // 0.0 – 2.0
    std::array<CategoryConfig, static_cast<std::size_t>(Category::Count)> categories{};
    bool  hotbarPitchBySlot      = true;
    float pitchJitter            = 0.05f; // 0.0 – 0.2, +/- range applied deterministically from seed
    int   typingMinIntervalMs    = 35;
    int   inventoryMinIntervalMs = 40;

    CategoryConfig&       at(Category c) { return categories[static_cast<std::size_t>(c)]; }
    CategoryConfig const& at(Category c) const { return categories[static_cast<std::size_t>(c)]; }
};

// Tolerant JSON: unknown keys ignored, missing/invalid keys keep defaults, values clamped.
// Never throws. Returns defaults on malformed input; sets *error (if given) to a short message.
Config      parseConfig(std::string_view jsonText, std::string* error = nullptr);
std::string serializeConfig(Config const& config); // pretty-printed, 4-space indent, trailing newline

std::string_view categoryKey(Category c); // "hotbar", "screen", ... (JSON keys)
Category         categoryOf(UiEvent e);
ItemKind         classifyItem(std::string_view itemId); // "minecraft:oak_planks" or "oak_planks"

struct EventContext {
    int              slot  = -1; // hotbar slot 0–8 for HotbarSelect
    std::string_view itemId{};   // item involved, if known
    std::uint32_t    seed  = 0;  // caller-provided randomness for jitter / variant choice
};

struct SoundRequest {
    std::string name;   // vanilla Bedrock sound event, e.g. "random.click"
    float       volume; // already multiplied by master and category volume
    float       pitch;
};

// Turns UI events into sound requests, applying config, per-category rate limits and jitter.
class SoundPlanner {
public:
    explicit SoundPlanner(Config config = {});
    void          setConfig(Config const& config);
    Config const& config() const { return mConfig; }

    // nowMs: monotonic milliseconds. Returns nullopt when disabled, volume is 0 or rate-limited.
    std::optional<SoundRequest> plan(UiEvent event, EventContext const& ctx, std::uint64_t nowMs);

    // Every sound name the planner can emit (for startup validation / README).
    static std::array<std::string_view, 256> const& knownSoundNames(std::size_t* count);

private:
    Config                                                               mConfig;
    std::array<std::uint64_t, static_cast<std::size_t>(Category::Count)> mLastMs{};
    std::array<bool, static_cast<std::size_t>(Category::Count)>          mHasLast{};
};

} // namespace sounds
