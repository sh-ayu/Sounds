#include "mod/Events.hpp"

#include "mod/LLCompat.h"

#include <ll/api/memory/Hook.h>
#include <ll/api/mod/RegisterHelper.h>
#include <ll/api/service/TargetedBedrock.h>
#include <mc/client/game/ClientInstance.h>
#include <mc/client/game/MinecraftGame.h>
#include <mc/client/gui/screens/controllers/ContainerScreenController.h>
#include <mc/client/player/LocalPlayer.h>
#include <mc/client/sound/SoundEngine.h>
#include <mc/deps/input/TextEditContext.h>
#include <mc/deps/input/win/HIDControllerGameCoreDesktop.h>
#include <mc/legacy/ActorRuntimeID.h>
#include <mc/network/LoopbackPacketSender.h>
#include <mc/world/effect/MobEffectInstance.h>
#include <mc/world/item/ItemStack.h>

#include <array>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <memory>
#include <mutex>
#include <optional>
#include <random>
#include <set>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

using llcompat::raw;

namespace sounds::mod {
namespace {

using Clock = std::chrono::steady_clock;
using namespace std::chrono_literals;
using namespace std::string_view_literals;

// VanillaSounded: containers whose block already plays an open/close sound in vanilla
// (chests, ender chests, barrels, shulker boxes); Sounds stays quiet for them.
enum class Screen { None, Inventory, Container, VanillaSounded, Chat };

Screen classifyScreen(std::string_view name) {
    if (auto const dot = name.find_last_of('.'); dot != std::string_view::npos) name.remove_prefix(dot + 1);
    if (name == "inventory_screen" || name == "inventory_screen_pocket" || name == "creative_inventory_screen") {
        return Screen::Inventory;
    }
    if (name == "chat_screen") return Screen::Chat;
    constexpr std::array vanillaSounded{
        "small_chest_screen"sv, "large_chest_screen"sv, "chest_screen"sv, "ender_chest_screen"sv,
        "barrel_screen"sv, "shulker_box_screen"sv,
    };
    for (auto const container : vanillaSounded) {
        if (name == container) return Screen::VanillaSounded;
    }
    constexpr std::array containers{
        "furnace_screen"sv, "blast_furnace_screen"sv,
        "smoker_screen"sv, "hopper_screen"sv, "dispenser_screen"sv, "dropper_screen"sv,
        "brewing_stand_screen"sv, "beacon_screen"sv, "enchanting_screen"sv, "anvil_screen"sv,
        "smithing_table_screen"sv, "smithing_table_2_screen"sv, "loom_screen"sv, "grindstone_screen"sv, "cartography_screen"sv,
        "stonecutter_screen"sv, "crafter_screen"sv, "horse_screen"sv, "trade_screen"sv, "trade_2_screen"sv,
        "crafting_screen"sv, "crafting_screen_pocket"sv, "data_driven_container_screen"sv,
    };
    for (auto const container : containers) {
        if (name == container) return Screen::Container;
    }
    return Screen::None;
}

std::optional<UiEvent> screenEvent(Screen screen, bool opening) {
    switch (screen) {
    case Screen::Inventory: return opening ? UiEvent::InventoryOpen : UiEvent::InventoryClose;
    case Screen::Container: return opening ? UiEvent::ContainerOpen : UiEvent::ContainerClose;
    case Screen::Chat: return opening ? UiEvent::ChatOpen : UiEvent::ChatClose;
    case Screen::VanillaSounded:
    case Screen::None: return std::nullopt;
    }
    return std::nullopt;
}

struct PendingEvent {
    UiEvent event;
    std::string item;
    Clock::time_point observedAt;
};

class Mod {
public:
    bool load();
    bool enable();
    bool disable();

    void enqueue(UiEvent event, std::string item);
    void onFrame();

private:
    void reloadConfig();
    void play(SoundPlayerInterface& player, UiEvent event, Clock::time_point time,
              std::string_view item = {}, int slot = -1);

    std::shared_ptr<ll::mod::NativeMod> mSelf;
    std::filesystem::path mConfigPath;
    std::optional<std::filesystem::file_time_type> mConfigTime;
    Clock::time_point mNextConfigCheck{};
    SoundPlanner mPlanner;
    std::mt19937 mRandom;
    SoundPlayerInterface* mLastSoundPlayer = nullptr;
    std::unordered_map<std::string, unsigned> mSoundFailures;

    // Packet and input hooks queue observations. The frame hook owns sound playback.
    std::mutex mQueueMutex;
    std::vector<PendingEvent> mPending;
    bool mEnabled = false;

    LocalPlayer const* mLastPlayer = nullptr;
    ActorRuntimeID mLastPlayerId;
    int mLastSlot = -1;
    Screen mLastScreen = Screen::None;
    std::set<uint> mLastEffects;
    std::string mLastCursorItem;
    int mLastCursorCount = 0;

    bool mFrameHook = false;
    bool mPacketHook = false;
    bool mQuickMoveHook = false;
    bool mTextHook = false;
    bool mBackspaceHook = false;
};

Mod instance;

LL_TYPE_INSTANCE_HOOK(FrameHook, ll::memory::HookPriority::Normal, MinecraftGame, &MinecraftGame::$update, void) {
    origin();
    try {
        instance.onFrame();
    } catch (...) {
    }
}

LL_TYPE_INSTANCE_HOOK(PacketHook, ll::memory::HookPriority::Normal, LoopbackPacketSender,
                      &LoopbackPacketSender::$sendToServer, void, Packet& packet) {
    try {
        observePacket(packet);
    } catch (...) {
    }
    origin(packet);
}

LL_TYPE_INSTANCE_HOOK(QuickMoveHook, ll::memory::HookPriority::Normal, ContainerScreenController,
                      &ContainerScreenController::_handleAutoPlace, void, int amount,
                      std::string const& collection, int index) {
    std::string item;
    try {
        if (index >= 0) item = itemId(_getItemStack(collection, index));
    } catch (...) {
    }
    origin(amount, collection, index);
    try {
        if (!item.empty()) queueEvent(UiEvent::SlotQuickMove, std::move(item));
    } catch (...) {
    }
}

LL_TYPE_INSTANCE_HOOK(TextHook, ll::memory::HookPriority::Normal, TextEditContext,
                      &TextEditContext::feedText, void, std::string_view text) {
    std::optional<std::string> previous;
    try {
        if (mIsEnabled && !text.empty()) previous = raw(mCurrentUtf8Text);
    } catch (...) {
    }
    origin(text);
    try {
        if (previous && *previous != raw(mCurrentUtf8Text)) queueEvent(UiEvent::KeyTyped);
    } catch (...) {
    }
}

LL_TYPE_INSTANCE_HOOK(BackspaceHook, ll::memory::HookPriority::Normal, HIDControllerGameCoreDesktop,
                      &HIDControllerGameCoreDesktop::$onKeyDown, void, int keyCode,
                      Bedrock::Input::KeyboardEventProcessor::InputOrigin inputOrigin) {
    constexpr int backspaceKey = 0x08;
    constexpr int deleteKey = 0x2E;
    bool observe = false;
    std::size_t before = 0;
    try {
        if (keyCode == backspaceKey || keyCode == deleteKey) {
            auto const& edit = raw(mEditContext);
            observe = edit.mIsEnabled;
            if (observe) before = raw(edit.mCurrentUtf8Text).size();
        }
    } catch (...) {
        observe = false;
    }
    origin(keyCode, inputOrigin);
    try {
        if (observe && raw(raw(mEditContext).mCurrentUtf8Text).size() < before) queueEvent(UiEvent::Backspace);
    } catch (...) {
    }
}

bool Mod::load() {
    mSelf = ll::mod::NativeMod::current();
    if (!mSelf) return false;

    mConfigPath = mSelf->getConfigDir() / "config.json";
    mRandom.seed(std::random_device{}());
    try {
        if (!std::filesystem::exists(mConfigPath)) {
            std::filesystem::create_directories(mConfigPath.parent_path());
            std::ofstream out(mConfigPath, std::ios::binary);
            out.exceptions(std::ios::failbit | std::ios::badbit);
            out << serializeConfig(Config{});
            out.close();
        }
        reloadConfig();
    } catch (std::exception const& error) {
        mSelf->getLogger().warn("Unable to initialize Sounds config ({})", error.what());
    }
    return true;
}

void Mod::reloadConfig() {
    std::error_code error;
    auto const stamp = std::filesystem::last_write_time(mConfigPath, error);
    if (error) {
        if (error == std::errc::no_such_file_or_directory) mConfigTime.reset();
        return;
    }
    if (mConfigTime == stamp) return;

    constexpr std::size_t maxBytes = 64 * 1024;
    std::ifstream in(mConfigPath, std::ios::binary);
    if (!in) return;
    std::string contents(maxBytes + 1, '\0');
    in.read(contents.data(), static_cast<std::streamsize>(contents.size()));
    if (in.bad()) return;
    mConfigTime = stamp;
    if (!in.eof()) {
        mSelf->getLogger().warn("Sounds config exceeds 64 KiB");
        return;
    }
    contents.resize(static_cast<std::size_t>(in.gcount()));
    std::string parseError;
    mPlanner.setConfig(parseConfig(contents, &parseError));
    if (!parseError.empty()) mSelf->getLogger().warn("Sounds config ({})", parseError);
}

template <class Hook>
bool installHook(ll::mod::NativeMod& self, std::string_view description) {
    if (Hook::hook() == 0) return true;
    self.getLogger().warn("Could not install the Sounds {} hook", description);
    return false;
}

template <class Hook>
bool uninstallHook(bool& installed) {
    if (!installed) return true;
    installed = !Hook::unhook();
    return !installed;
}

bool Mod::enable() {
    mFrameHook = installHook<FrameHook>(*mSelf, "frame");
    if (!mFrameHook) return false;
    mPacketHook = installHook<PacketHook>(*mSelf, "outgoing packet");
    mQuickMoveHook = installHook<QuickMoveHook>(*mSelf, "quick-move");
    mTextHook = installHook<TextHook>(*mSelf, "text input");
    mBackspaceHook = installHook<BackspaceHook>(*mSelf, "Windows text deletion");
    std::lock_guard lock(mQueueMutex);
    mLastPlayer = nullptr;
    mLastSoundPlayer = nullptr;
    mNextConfigCheck = {};
    mEnabled = true;
    return true;
}

bool Mod::disable() {
    {
        std::lock_guard lock(mQueueMutex);
        mEnabled = false;
        mPending.clear();
    }
    bool const backspace = uninstallHook<BackspaceHook>(mBackspaceHook);
    bool const text = uninstallHook<TextHook>(mTextHook);
    bool const quickMove = uninstallHook<QuickMoveHook>(mQuickMoveHook);
    bool const packet = uninstallHook<PacketHook>(mPacketHook);
    bool const frame = uninstallHook<FrameHook>(mFrameHook);
    return backspace && text && quickMove && packet && frame;
}

void Mod::enqueue(UiEvent event, std::string item) {
    std::lock_guard lock(mQueueMutex);
    if (mEnabled && mPending.size() < 256) mPending.push_back({event, std::move(item), Clock::now()});
}

void Mod::play(SoundPlayerInterface& player, UiEvent event, Clock::time_point time, std::string_view item, int slot) {
    auto const now = std::chrono::duration_cast<std::chrono::milliseconds>(time.time_since_epoch()).count();
    auto const request = mPlanner.plan(event, {slot, item, static_cast<std::uint32_t>(mRandom())},
                                       static_cast<std::uint64_t>(now));
    if (!request) return;

    constexpr unsigned failureLimit = 8;
    auto const failed = mSoundFailures.find(request->name);
    if (failed != mSoundFailures.end() && failed->second >= failureLimit) return;

    if (player.playUI(request->name, request->volume, request->pitch) != 0) {
        mSoundFailures.erase(request->name);
    } else if (++mSoundFailures[request->name] >= failureLimit) {
        mSelf->getLogger().warn("Sound '{}' is unavailable and will be skipped", request->name);
    }
}

void Mod::onFrame() {
    std::vector<PendingEvent> pending;
    Clock::time_point now;
    {
        std::lock_guard lock(mQueueMutex);
        if (!mEnabled) return;
        pending.swap(mPending);
        now = Clock::now();
    }

    if (now >= mNextConfigCheck) {
        mNextConfigCheck = now + 1s;
        reloadConfig();
    }

    auto const client = ll::service::getClientInstance();
    auto* const local = client ? client->getLocalPlayer() : nullptr;
    if (!local) {
        mLastPlayer = nullptr;
        mLastSoundPlayer = nullptr;
        mSoundFailures.clear();
        return;
    }

    auto const engine = client->getSoundEngine();
    SoundPlayerInterface* const sound = engine.get();
    if (!sound) return;
    if (mLastSoundPlayer != sound) {
        mLastSoundPlayer = sound;
        mSoundFailures.clear();
    }

    auto const localId = local->getRuntimeID();
    bool const samePlayer = mLastPlayer == local && mLastPlayerId == localId;
    mLastPlayer = local;
    mLastPlayerId = localId;

    int const slot = local->getSelectedItemSlot();
    auto const screen = classifyScreen(client->getTopScreenName());
    std::set<uint> effects;
    for (auto const& effect : local->getAllEffects()) effects.insert(effect.mId);

    // The item held on the mouse cursor in any container screen (PlayerUISlot::CursorSelected).
    auto const& cursorStack = raw(local->mPlayerUIContainer).getItem(0);
    std::string cursorItem = itemId(cursorStack);
    int const cursorCount = cursorItem.empty() ? 0 : static_cast<int>(cursorStack.mCount);
    std::string const previousCursorItem = std::exchange(mLastCursorItem, cursorItem);
    int const previousCursorCount = std::exchange(mLastCursorCount, cursorCount);

    int const previousSlot = std::exchange(mLastSlot, slot);
    auto const previousScreen = std::exchange(mLastScreen, screen);
    mLastEffects.swap(effects);
    if (!samePlayer) return;

    for (auto const& event : pending) play(*sound, event.event, event.observedAt, event.item);
    // Cursor changes: taking an item onto it, putting it (or part of it) down, swapping.
    if (previousCursorItem.empty() && !cursorItem.empty()) {
        play(*sound, UiEvent::SlotPickup, now, cursorItem);
    } else if (!previousCursorItem.empty() && cursorItem.empty()) {
        play(*sound, UiEvent::SlotPlace, now, previousCursorItem);
    } else if (previousCursorItem != cursorItem) {
        play(*sound, UiEvent::SlotPickup, now, cursorItem);
    } else if (cursorCount < previousCursorCount) {
        play(*sound, UiEvent::SlotPlace, now, cursorItem);
    } else if (cursorCount > previousCursorCount) {
        play(*sound, UiEvent::SlotPickup, now, cursorItem);
    }
    if (slot != previousSlot && slot >= 0 && slot < 9) {
        play(*sound, UiEvent::HotbarSelect, now, itemId(local->getSelectedItem()), slot);
    }
    if (screen != previousScreen) {
        if (auto closed = screenEvent(previousScreen, false)) play(*sound, *closed, now);
        if (auto opened = screenEvent(screen, true)) play(*sound, *opened, now);
    }
    for (auto const id : mLastEffects) {
        if (!effects.contains(id)) play(*sound, UiEvent::EffectAdded, now);
    }
    for (auto const id : effects) {
        if (!mLastEffects.contains(id)) play(*sound, UiEvent::EffectRemoved, now);
    }
}

} // namespace

void queueEvent(UiEvent event, std::string item) {
    instance.enqueue(event, std::move(item));
}

} // namespace sounds::mod

LL_REGISTER_MOD(sounds::mod::Mod, sounds::mod::instance)
