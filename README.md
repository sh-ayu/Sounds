# Sounds for LeviMC

[日本語](README.ja.md)

![Sounds](assets/icon.png)

Sounds is a client-side LeviLamina mod for **Minecraft Bedrock Edition** that adds small, quiet feedback sounds to the parts of the game that have none: scrolling the hotbar, moving items around, opening a chest, dropping a stack, typing in chat. It is a fan-made Windows port of the idea behind the Java Edition mods [Sounds](https://github.com/IMB11/Sounds) by IMB11 and [ExtraSounds](https://github.com/henkelmax/extra-sounds) by henkelmax. No code or assets are copied from either mod, only **vanilla Bedrock sound events** are played, and no audio files are shipped. Everything runs on your own client, so it works on any server, single-player included.

## Features

Each event has its own quiet vanilla sound, and every category can be turned off or turned down separately.

| Event | Category | Sound |
| --- | --- | --- |
| Hotbar slot changed (scroll wheel or number keys) | Hotbar | `random.click`, pitch rises with the slot |
| Inventory / player screen opened or closed | Screens | `random.pop2` |
| Chest, barrel, shulker box, furnace, and other container screens | Screens | `random.chestopen` / `random.chestclosed` |
| Take an item onto the cursor | Inventory | Material sound (see below) |
| Place an item on the cursor's slot, or move a stack with shift-click or quick move | Inventory | `random.pop`, material-dependent pitch |
| Swap an item with the offhand | Inventory | `random.pop2`, or `armor.equip_generic` for armor |
| Drop an item | Drops | `random.pop` |
| Open / close chat | Chat | `random.pop` |
| Send a chat message or a command | Chat | `random.orb` |
| Type a character / backspace | Typing | `random.click`, a different pitch for each |
| Status effect gained / lost | Effects | `random.levelup` / `note.chime` |

The container list covers small and large chests, ender chests, barrels, shulker boxes, furnaces, blast furnaces, smokers, hoppers, dispensers and droppers, brewing stands, beacons, enchanting tables, anvils, smithing tables, looms, grindstones, cartography tables, stonecutters, crafters, horses, villagers and wandering traders, crafting tables, and data-driven container screens.

Take sounds depend on the item, so moving a sword, a block of iron, and a flower all sound different. Sounds are grouped by material:

- wood and plants: `dig.wood` (crafting tables, chests, boats, and signs use it too), `dig.grass`
- stone and soil: `dig.stone`, `dig.gravel`
- metal: `note.iron_xylophone`; gems and ores: `note.pling`
- glass and bottles: `random.glass`
- wool: `dig.cloth`
- tools and weapons: `dig.wood`, `note.hat`
- armor: `armor.equip_leather`
- food: `random.burp`; paper, maps, books: `item.book.page_turn`
- buckets: `bucket.fill_water`

Item classification is rule-based on the item id (`minecraft:iron_pickaxe` is a tool, `minecraft:glass_bottle` is a bottle, `minecraft:golden_apple` is food, and so on). Modded items follow the same rules, and anything unrecognised uses the generic `random.pop2`.

## Installation

**Requirements:** Minecraft Bedrock `1.26.60` for Windows x64 and LeviLamina Client `26.60.x`.

- **LeviLauncher:** use [Install Sounds](levilauncher://install/github.com/sh-ayu/Sounds?version=1.0.0), or install LeviLamina Client first and add this mod from the launcher.
- **lip:** `lip install github.com/sh-ayu/Sounds`
- **Manual:** download `Sounds-client-windows-x64.zip` from [Releases](https://github.com/sh-ayu/Sounds/releases) and extract the `Sounds` folder into your instance's `mods` folder, so that you get `mods/Sounds/Sounds.dll`.

The mod creates `mods/Sounds/config/config.json` on first start. Your file is kept when you update with lip or LeviLauncher, and edits are picked up while the game is running, so you can tune the volume without restarting.

## Configuration

| Key | Default | Range | Description |
| --- | --- | --- | --- |
| `enabled` | `true` | | Master switch for every sound. |
| `masterVolume` | `1.0` | 0–2 | Multiplied into every category. |
| `categories.<name>.enabled` | `true` | | Enable one category: `hotbar`, `screen`, `inventory`, `drop`, `chat`, `typing`, `effects`. |
| `categories.<name>.volume` | `1.0` | 0–2 | Extra volume for one category, on top of `masterVolume`. |
| `hotbarPitchBySlot` | `true` | | Raise the hotbar click pitch a little for each slot to the right. |
| `pitchJitter` | `0.05` | 0–0.2 | Random ± pitch variation so repeated sounds do not sound robotic. |
| `typingMinIntervalMs` | `35` | 0–1000 | Minimum time between typing clicks; `0` removes the limit. |
| `inventoryMinIntervalMs` | `40` | 0–1000 | Minimum time between item take/place sounds and between drop sounds; `0` removes the limit. |

Hotbar sounds are always limited to one per 25 ms. Missing or malformed keys are ignored and the default is used, so a hand-edited file with a typo never stops the mod from loading. Out-of-range values are clamped to the ranges above. Every option is also available in [Mod Menu](https://github.com/AFAlimru/ModMenuBE) in English and Japanese.

Sound levels follow the game's Master volume. If you set the game volume to zero, the mod is silent too.

## Known limitations

- Requires the Windows x64 client build of LeviLamina; the Android and console versions are not supported.
- Screens are detected by checking the current top screen name once per frame, so custom or modded screen names and screens that open and close faster than a frame may stay silent.
- Typing sounds depend on the text field's input path; some OreUI fields and IME composition may be silent.
- Inventory and chat sounds follow your client actions, so a request the server rejects can still play a sound; if an inventory request cannot be matched to the local item stack, the generic sound is used.
- Offhand sounds only cover explicit swap requests. Effect sounds track effect ids, so refreshing an effect's duration or amplifier is silent.
- Sounds are played through the client's non-positional UI sound API and only vanilla sound names are used, so a resource pack that removes a sound makes it silent (after 8 failed attempts the mod stops trying that sound).

## Building

Built with xmake 3.x and clang-cl.

```powershell
xmake f -m release -y
xmake build -y
```

The publishable folder is staged in `bin/Sounds/`, and the release asset packs that folder as `Sounds/` inside `Sounds-client-windows-x64.zip`.

The core logic is plain C++20 with no LeviLamina dependency, so it can be tested without the game. This needs nlohmann_json in xmake's package cache:

```powershell
xmake build sounds_tests
xmake run sounds_tests
```

The test binary prints `877 checks, 0 failed` when everything passes.

## Credits and license

This is an unofficial fan mod. It is inspired by [Sounds](https://github.com/IMB11/Sounds) by IMB11 and [ExtraSounds](https://github.com/henkelmax/extra-sounds) by henkelmax for Java Edition, with no code or assets taken from them and no sounds added from anywhere else. All audio is played through vanilla Bedrock sound events. Sounds is released under the [MIT License](LICENSE).
