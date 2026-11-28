# Changelog

## [1.0.0] - 2026-11-28

First public release for Minecraft Bedrock 1.26.60 and LeviLamina Client 26.60.x on Windows x64.

- Added quiet vanilla sound feedback for hotbar changes, inventory screens, container screens, item take/place/quick-move, offhand swaps, drops, chat open/close, sent messages and commands, typing, and status effects.
- Item take sounds are picked from the item id (wood, stone, metal, gems, glass, wool, plants, tools, weapons, armor, food, potions, paper, buckets), with a generic fallback for unrecognised and modded items.
- Added seven independently configurable categories with their own volume, a master volume, per-slot hotbar pitch, pitch variation, and rate limits for typing and inventory sounds.
- Config is tolerant: missing or malformed keys keep their defaults and out-of-range values are clamped. The file is hot-reloaded while the game runs.
- Added English and Japanese configuration labels for ModMenuBE.

### 日本語

Windows x64 の Minecraft Bedrock 1.26.60 と LeviLamina Client 26.60.x 向けの初回公開版です。

- ホットバーの切り替え、インベントリ画面、コンテナ画面、アイテムの取り出し・設置・クイックムーブ、オフハンドの入れ替え、アイテムの捨て、チャットの開閉と送信、キー入力、ステータス効果に、控えめなバニラの効果音を追加しました。
- アイテムを取り出す音はアイテム ID から選びます（木材・石・金属・宝石・ガラス・羊毛・植物・道具・武器・防具・食料・ポーション・紙・バケツ）。判別できないアイテムや MOD のアイテムは汎用の音になります。
- 7 つのカテゴリをそれぞれオン／オフ・音量設定できるほか、全体音量、スロットごとのホットバーの音程、音程のばらつき、キー入力とアイテム操作の最小間隔を設定できます。
- 設定ファイルは寛容に読み込みます。キーが欠けていても壊れていても既定値を使い、範囲外の値は補正します。ゲームの起動中でも編集内容を反映します。
- ModMenuBE 用に英語・日本語の設定ラベルを追加しました。
