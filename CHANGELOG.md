# Changelog

## [1.0.1] - 2026-12-14

### Fixed

- Fix `lip install`: depend on `github.com/LiteLDev/LeviLamina` with a version range instead of the removed `#client` variant / an exact version. No code changes; the DLL is the same as in v1.0.0.

## [1.0.0] - 2026-11-28

First public release for Minecraft Bedrock 1.26.60 and LeviLamina Client 26.60.x on Windows x64.

- Added quiet vanilla sound feedback for hotbar changes, inventory screens, container screens, item take/place/quick-move, offhand swaps, drops, chat open/close, sent messages and commands, typing, and status effects.
- Every item plays its own sound when it is taken, placed, swapped, quick-moved, dropped or selected on the hotbar: all ~1,350 vanilla blocks use their vanilla placement sound, and armor, tools, weapons, buckets, bottles, books, food and raw materials use a matching vanilla sound. Add-on items get a soft generic sound.
- Taking and placing items is detected from the cursor slot, so it works in every container screen, including creative and crafting.
- Added seven independently configurable categories with their own volume, a master volume, per-slot hotbar pitch, pitch variation, and rate limits for typing and inventory sounds.
- Config is tolerant: missing or malformed keys keep their defaults and out-of-range values are clamped. The file is hot-reloaded while the game runs.
- Added English and Japanese configuration labels for ModMenuBE.

### 日本語

Windows x64 の Minecraft Bedrock 1.26.60 と LeviLamina Client 26.60.x 向けの初回公開版です。

- ホットバーの切り替え、インベントリ画面、コンテナ画面、アイテムの取り出し・設置・クイックムーブ、オフハンドの入れ替え、アイテムの捨て、チャットの開閉と送信、キー入力、ステータス効果に、控えめなバニラの効果音を追加しました。
- アイテムを取る・置く・入れ替える・クイックムーブする・捨てる・ホットバーで選ぶと、そのアイテム自身の音が鳴ります。バニラのブロック約 1,350 種類はすべて置いたときのバニラの音、防具・道具・武器・バケツ・瓶・本・食べ物・素材はそれぞれに合ったバニラの音です。アドオンのアイテムは控えめな汎用の音になります。
- アイテムを取る・置く操作はカーソルのスロットから判定するので、クリエイティブや作業台を含むどのコンテナ画面でも鳴ります。
- 7 つのカテゴリをそれぞれオン／オフ・音量設定できるほか、全体音量、スロットごとのホットバーの音程、音程のばらつき、キー入力とアイテム操作の最小間隔を設定できます。
- 設定ファイルは寛容に読み込みます。キーが欠けていても壊れていても既定値を使い、範囲外の値は補正します。ゲームの起動中でも編集内容を反映します。
- ModMenuBE 用に英語・日本語の設定ラベルを追加しました。
