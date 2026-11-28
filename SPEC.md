# Sounds — spec (commander: Opus 5.5)

LeviLamina **client** mod for Minecraft Bedrock 1.26.60 (Windows, LeviLamina Client 26.60.x).
Inspired by the Java Edition mods *Sounds* (IMB11) and *ExtraSounds*: it adds small UI and
inventory feedback sounds that vanilla Bedrock lacks. Client-only, works on any server.

## Hard rules
- **Only vanilla Bedrock sound event names** (from the vanilla resource pack's
  `sound_definitions.json`). Ship **no audio files**, copy **no code or assets** from the Java mods.
- **Local-only**: sounds are played through the client sound engine
  (`ClientInstance::getSoundEngine()` → `SoundPlayerInterface::play`, see
  `../Footfall/src/Mod.cpp` around line 229). Never send packets, never modify gameplay state.
- Nothing may throw out of a hook. Missing sounds are skipped after repeated failures (Footfall pattern).
- Config loading must be **tolerant**: missing or extra fields keep defaults
  (simpRec once crashed because `ll::config::loadConfig` threw on a missing field — do not use it).
  The core owns JSON parsing (`sounds::parseConfig` / `sounds::serializeConfig`, nlohmann_json).

## Events (v1.0.0)
| UiEvent | Trigger (mod side) | Category |
|---|---|---|
| HotbarSelect | selected hotbar slot changed (scroll or number key) | Hotbar |
| InventoryOpen / InventoryClose | player inventory screen pushed / popped | Screen |
| ContainerOpen / ContainerClose | chest/barrel/shulker/furnace/etc. screen pushed / popped | Screen |
| SlotPickup | item taken onto the cursor in a container screen | Inventory |
| SlotPlace | cursor item placed into a slot | Inventory |
| SlotQuickMove | shift-click / quick move | Inventory |
| ItemDrop | item dropped (Q, or out of a screen) | Drop |
| OffhandSwap | swap with offhand | Inventory |
| ChatOpen / ChatClose | chat screen opened / closed | Chat |
| KeyTyped / Backspace | character typed / deleted in a text field (chat, sign, anvil, book) | Typing |
| MessageSent | chat message or command sent | Chat |
| EffectAdded / EffectRemoved | status effect gained / lost by the local player | Effects |

Detection preference for the mod: observe **outgoing packets** in `LoopbackPacketSender::$sendToServer`
(pattern: `../DynamicFPS/src/mod/ModMain.cpp:114`, always call `origin`) — e.g. ItemStackRequestPacket
actions (take/place/swap/drop), MobEquipmentPacket / PlayerHotbarPacket for slot changes, TextPacket /
CommandRequestPacket for MessageSent — and incoming MobEffectPacket or local-player effect hooks for effects.
Screen open/close and typing need UI-side hooks; pick whatever LeviLamina 26.60 headers support best.
If an event cannot be detected reliably, leave it unwired, keep the enum, and document it in README "Known limitations".

## Item classification (core)
`classifyItem(itemId)` maps a namespaced id like `minecraft:oak_planks` to an `ItemKind` by name rules
(suffixes/keywords). Each kind has its own pickup/place sound so moving a sword sounds different from moving dirt.

## Config (`mods/Sounds/config/config.json`)
`version`, `enabled`, `masterVolume` (0–2), per category `{enabled, volume}`, `hotbarPitchBySlot`,
`pitchJitter` (0–0.2), `typingMinIntervalMs`, `inventoryMinIntervalMs`. Hot-reload when the file changes.
Ship `modmenu.json` (ModMenuBE schema, en_US + ja_JP labels) like DynamicFPS.

## Layout & ownership
- `src/core/*` + `tests/CoreTests.cpp` — pure C++20, no LeviLamina. **Owner: DeepSeek.**
- `src/mod/*`, `xmake.lua`, `assets/icon.png`, build + `dist/` zip — **Owner: GPT-6.2 Sol.**
- `README.md`, `README.ja.md`, `CHANGELOG.md`, `LICENSE` (MIT, sh-ayu), `tooth.json`, `lip.toml`,
  `manifest.json`, `modmenu.json` — **Owner: DeepSeek.**
- `src/core/SoundsCore.hpp` is the contract written by the commander. Do not change signatures without
  telling the commander; adding helpers is fine.

## Release target (prepare only — do NOT create the GitHub repo, push, or publish)
- id `github.com/sh-ayu/Sounds`, version `1.0.0`, asset `Sounds-client-windows-x64.zip` containing `Sounds/`
  (`Sounds.dll`, `manifest.json`, `modmenu.json`, `icon.png`), placed at `mods/Sounds/`, preserve
  `mods/Sounds/config/config.json`. Dependency `github.com/LiteLDev/LeviLamina#client` `26.60.*`.
- Mirror `../DynamicFPS/tooth.json` and `../Neat/lip.toml` formats.
