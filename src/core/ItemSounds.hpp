// Sounds for LeviLamina: per-item sound lookup. No LeviLamina dependency.
#pragma once

#include <string_view>
#include <vector>

namespace sounds {

struct ItemSound {
    std::string_view name;          // vanilla Bedrock sound event
    float            base  = 0.3f;  // pre-multiplier volume
    float            pitch = 1.0f;
};

// The sound an item makes when it is moved in a container, picked from the item's own identity:
// block items use their vanilla placement sound (from blocks.json), other items a matching
// vanilla sound (armor equip by material, buckets, bottles, books, food, ...).
// Returns a sound with an empty name only for an empty id.
ItemSound itemSound(std::string_view itemId);

// Every distinct name itemSound() can return.
std::vector<std::string_view> const& itemSoundNames();

} // namespace sounds
