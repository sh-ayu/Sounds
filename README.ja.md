# Sounds for LeviMC

[English](README.md)

![Sounds](assets/icon.png)

Sounds は、**Minecraft Bedrock Edition** に小さく控えめな効果音を足すクライアント側の LeviLamina MOD です。ホットバーの切り替え、アイテムの移動、チェストを開く、スタックを捨てる、チャットで文字を打つ——バニラでは無音の操作にそっと音が付きます。Java Edition の MOD [Sounds](https://github.com/IMB11/Sounds)（IMB11 さん）と [ExtraSounds](https://github.com/henkelmax/extra-sounds)（henkelmax さん）の考え方を Windows 向けに移植したファンメイドの MOD で、どちらからもコードや素材は流用していません。鳴らすのは**バニラ Bedrock のサウンドイベント**だけで、音声ファイルは一切同梱しません。すべて自分のクライアント上で動くので、シングルプレイはもちろん、どのサーバーでも使えます。

## できること

イベントごとに控えめなバニラの効果音が鳴り、カテゴリ単位でオフにしたり音量を下げたりできます。

| イベント | カテゴリ | 鳴る音 |
| --- | --- | --- |
| ホットバーのスロットを変更（ホイール・数字キー） | ホットバー | `random.click`（右のスロットほど音程が上がる） |
| インベントリ／プレイヤー画面を開く・閉じる | 画面 | `random.pop2` |
| チェスト、バレル、シュルカーボックス、かまどなどのコンテナ画面 | 画面 | `random.chestopen` / `random.chestclosed` |
| カーソルにアイテムを取る | インベントリ | アイテムに応じた音（下記） |
| アイテムを置く、Shift クリックやクイックムーブで移動 | インベントリ | `random.pop`（アイテムで変わる音程） |
| オフハンドのアイテムと入れ替える | インベントリ | `random.pop2`（防具なら `armor.equip_generic`） |
| アイテムを捨てる | 捨てる | `random.pop` |
| チャットを開く・閉じる | チャット | `random.pop` |
| チャットメッセージやコマンドを送信 | チャット | `random.orb` |
| 文字を入力・バックスペース | キー入力 | `random.click`（それぞれ違う音程） |
| ステータス効果が付与・解除 | ステータス効果 | `random.levelup` / `note.chime` |

コンテナ画面には、大小のチェスト、エンダーチェスト、バレル、シュルカーボックス、かまど、溶鉱炉、燻製器、ホッパー、ディスペンサー、ドロッパー、醸造台、ビーコン、エンチャントテーブル、金床、鍛冶台、織機、砥石、製図台、石切り台、作業台、馬、村人と行商人、データドリブンのコンテナ画面が含まれます。

取る音はアイテムによって変わるので、剣を動かすとき、鉄ブロックを動かすとき、花を動かすときで音が違います。音は素材ごとにまとめてあります。

- 木材・植物: `dig.wood`（作業台・チェスト・ボート・看板もこれ）、`dig.grass`
- 石・土: `dig.stone`、`dig.gravel`
- 金属: `note.iron_xylophone`、宝石と鉱石: `note.pling`
- ガラス・瓶: `random.glass`
- 羊毛: `dig.cloth`
- 道具・武器: `dig.wood`、`note.hat`
- 防具: `armor.equip_leather`
- 食料: `random.burp`、紙・地図・本: `item.book.page_turn`
- バケツ: `bucket.fill_water`

アイテムの分類はアイテム ID に基づくルール式です（`minecraft:iron_pickaxe` は道具、`minecraft:glass_bottle` は瓶、`minecraft:golden_apple` は食べ物、といった具合）。MOD で追加されたアイテムも同じルールで分類し、どれにも当てはまらないものは汎用の `random.pop2` になります。

## 導入

**必要なもの:** Windows x64 版 Minecraft Bedrock `1.26.60` と LeviLamina Client `26.60.x` です。

- **LeviLauncher:** [Install Sounds](levilauncher://install/github.com/sh-ayu/Sounds?version=1.0.0) から導入できます。LeviLamina Client を先に入れてから、ランチャーでこの MOD を追加する方法でもかまいません。
- **lip:** `lip install github.com/sh-ayu/Sounds`
- **手動:** [Releases](https://github.com/sh-ayu/Sounds/releases) から `Sounds-client-windows-x64.zip` を取得し、中の `Sounds` フォルダーをインスタンスの `mods` フォルダーに入れます。`mods/Sounds/Sounds.dll` の形になっていれば OK です。

初回起動時に `mods/Sounds/config/config.json` を作成します。lip や LeviLauncher で更新しても手元の設定ファイルは残り、編集中の内容はゲームを動かしたまま反映されるので、再起動せずに音量を調整できます。

## 設定

| キー | 既定値 | 範囲 | 説明 |
| --- | --- | --- | --- |
| `enabled` | `true` | | すべての音のオン／オフ。 |
| `masterVolume` | `1.0` | 0〜2 | すべてのカテゴリに掛かる全体音量。 |
| `categories.<name>.enabled` | `true` | | カテゴリ単位のオン／オフ。`hotbar`、`screen`、`inventory`、`drop`、`chat`、`typing`、`effects` が使えます。 |
| `categories.<name>.volume` | `1.0` | 0〜2 | カテゴリごとの音量。`masterVolume` にさらに掛かります。 |
| `hotbarPitchBySlot` | `true` | | 右のスロットほどホットバーのクリック音を少し高くします。 |
| `pitchJitter` | `0.05` | 0〜0.2 | 同じ音が繰り返しても機械的に聞こえないよう、音程をランダムに±ずらします。 |
| `typingMinIntervalMs` | `35` | 0〜1000 | タイピング音の最小間隔。`0` で制限なしにします。 |
| `inventoryMinIntervalMs` | `40` | 0〜1000 | アイテムの取り出し・設置音と、捨てる音の最小間隔。`0` で制限なしにします。 |

ホットバーの音は常に 25 ms に 1 回までに間引きます。キーが足りなかったり壊れていたりしても無視して既定値で動くので、手で編集して書き間違えても MOD の読み込みが止まることはありません。範囲外の値は上の範囲に収まるよう補正されます。すべての項目は [Mod Menu](https://github.com/AFAlimru/ModMenuBE) から英語・日本語で変更できます。

音量はゲームの Master 音量に従います。ゲームの音量を 0 にすると、この MOD も無音になります。

## 既知の制限

- Windows x64 版の LeviLamina クライアント専用です。Android 版やコンソール版は対応していません。
- 画面の判定はフレームごとに現在の最前面画面の名前を確認する方式なので、自作 MOD などの画面名や、1 フレームより短い開閉は音が鳴らないことがあります。
- タイピング音はテキスト入力欄の入力経路に依存します。一部の OreUI の入力欄や IME の変換中は無音になることがあります。
- インベントリとチャットの音はクライアント側の操作に従うので、サーバーに拒否されたリクエストでも音が鳴ることがあります。また、インベントリのリクエストと手元のアイテムスタックを照合できない場合は汎用の音になります。
- オフハンドの音は明示的な入れ替えリクエストだけを対象にしています。ステータス効果の音は効果 ID で追跡するので、効果時間や強度の更新では音が鳴りません。
- 音はクライアントの定位なし（UI 用）サウンド API で、バニラのサウンド名だけで再生します。そのため、音を削除するリソースパックを入れると無音になります（8 回失敗すると、その音は試すのをやめます）。

## ビルド

xmake 3.x と clang-cl でビルドします。

```powershell
xmake f -m release -y
xmake build -y
```

配布用フォルダーは `bin/Sounds/` に出力され、リリース用のアセットはそれを `Sounds/` として `Sounds-client-windows-x64.zip` にまとめたものです。

コアロジックは LeviLamina に依存しない素の C++20 なので、ゲームなしでテストできます。nlohmann_json が xmake のパッケージキャッシュにある必要があります。

```powershell
xmake build sounds_tests
xmake run sounds_tests
```

すべて通るとテストが `877 checks, 0 failed` と表示します。

## クレジット・ライセンス

非公式のファンメイド MOD です。Java Edition の [Sounds](https://github.com/IMB11/Sounds)（IMB11 さん）と [ExtraSounds](https://github.com/henkelmax/extra-sounds)（henkelmax さん）から着想を得ていますが、コードや素材は流用しておらず、どこからも音声を持ち込んでいません。再生するのはすべてバニラ Bedrock のサウンドイベントです。Sounds は [MIT License](LICENSE) で公開しています。
