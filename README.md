# Sounds for LeviMC

[日本語](README.ja.md)

![Sounds](assets/icon.png)

Sounds is a client-side LeviLamina mod for **Minecraft Bedrock Edition** that adds small, quiet feedback sounds to the parts of the game that have none: scrolling the hotbar, moving items around, opening a chest, dropping a stack, typing in chat. It is a fan-made Windows port of the idea behind the Java Edition mods [Sounds](https://github.com/IMB11/Sounds) by IMB11 and [ExtraSounds](https://modrinth.com/mod/extrasounds). No code or assets are copied from either mod, only **vanilla Bedrock sound events** are played, and no audio files are shipped. Everything runs on your own client, so it works on any server, single-player included.

## Features

Each event has its own quiet vanilla sound, and every category can be turned off or turned down separately.

| Event | Category | Sound |
| --- | --- | --- |
| Hotbar slot changed (scroll wheel or number keys) | Hotbar | The selected item's own sound (a click for an empty slot); pitch rises with the slot |
| Inventory / player screen opened or closed | Screens | `random.pop2` |
| Chest, barrel, shulker box, furnace, and other container screens | Screens | `random.chestopen` / `random.chestclosed` |
| Take an item onto the cursor, put it (or part of it) down, swap it | Inventory | The item's own sound (see below) |
| Move a stack with shift-click or quick move | Inventory | The item's own sound |
| Swap an item with the offhand | Inventory | The item's own sound |
| Drop an item | Drops | The item's own sound (`random.pop` when the item is unknown) |
| Open / close chat | Chat | `random.pop` |
| Send a chat message or a command | Chat | `random.orb` |
| Type a character / backspace | Typing | `random.click`, a different pitch for each |
| Status effect gained / lost | Effects | `random.levelup` / `note.chime` |

The container list covers small and large chests, ender chests, barrels, shulker boxes, furnaces, blast furnaces, smokers, hoppers, dispensers and droppers, brewing stands, beacons, enchanting tables, anvils, smithing tables, looms, grindstones, cartography tables, stonecutters, crafters, horses, villagers and wandering traders, crafting tables, and data-driven container screens. Taking and placing items is detected by watching the item on your cursor, so it works in every container screen, including creative and crafting.

Every item makes its own sound:

- **Blocks** (all ~1,350 vanilla blocks) play their vanilla placement sound, so planks sound like wood, wool like cloth, copper like copper, amethyst like amethyst. The table is generated from Mojang's [bedrock-samples](https://github.com/Mojang/bedrock-samples) `blocks.json` by `scripts/gen_block_sounds.py`.
- **Armor** plays the equip sound of its material (leather, chainmail, iron, gold, diamond, netherite, copper, elytra, wolf armor).
- **Tools and weapons** sound like their material; bows, crossbows, tridents, maces, spears, shields, spyglasses and flint and steel have their own sounds.
- **Buckets and bottles** use the matching fill sound (water, lava, powder snow, fish, potions, dragon's breath).
- **Books, paper and maps** turn a page, **food** is eaten, **ingots, gems, string, bones, dust, seeds, eggs, snowballs, music discs** and other materials use the sound of what they are made of.
- Anything else (including add-on items) gets a soft `random.pop2`.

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
- Inventory and chat sounds follow your client actions, so an action the server rejects can still play a sound. Items from add-ons that are not vanilla blocks get the generic sound.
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

This is an unofficial fan mod. It is inspired by [Sounds](https://github.com/IMB11/Sounds) by IMB11 and [ExtraSounds](https://modrinth.com/mod/extrasounds) for Java Edition, with no code or assets taken from them and no sounds added from anywhere else. All audio is played through vanilla Bedrock sound events. Sounds is released under the [MIT License](LICENSE).
