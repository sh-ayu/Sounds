# Sounds 作業メモ

- 対象インスタンス: `%LOCALAPPDATA%\LeviLauncher\Instances\マイ1.26.60.05インスタンス\mods\Sounds`（差し替え前の DLL は `mod-backups\Sounds`）
- 公開範囲: `github.com/sh-ayu/Sounds`、タグ `v1.0.0`、アセット `Sounds-client-windows-x64.zip`（`Sounds/` → `mods/Sounds/`）。
- アイコン: `assets/icon.png`（420×420、PIL で生成したオリジナル）。
- ブロック音の対応表: `src/core/BlockSoundTable.inc` は `scripts/gen_block_sounds.py` で Mojang/bedrock-samples の `resource_pack/blocks.json` と `resource_pack/sounds/sound_definitions.json` から生成。使う音名はすべて同じ `sound_definitions.json` に存在することを確認済み（156 種）。

## 2026-11-28 アイテムごとの音（v1.0.0 未公開のまま修正）

- 実機の指摘:「変わってない」「基本的に全てのアイテムの音を鳴らしてほしい」。
- 変更: 取る・置くの判定を ItemStackRequest 照合からカーソルスロット（`mPlayerUIContainer` slot 0）の毎フレーム比較に変更。全アイテムに固有音（ブロックは配置音、それ以外は個別ルール）。ホットバー選択・捨てる・オフハンド・クイックムーブも同じアイテム音。
- ビルド・テスト: `sounds_tests` 1197 checks, 0 failed。`Sounds.dll` ビルド成功。
- 配置: 上記インスタンスへ配置し SHA-256 一致を確認（22:48 頃）。
- 起動ログでの読み込み: 新ビルドでは未確認。
- ゲーム内確認: 未実施。確認手順は README の機能表どおり（インベントリで木材・羊毛・鉄インゴット・ダイヤの防具などを取って置く、ホットバーをスクロール）。
- 残り: チェストなどの開閉音がバニラの音と二重になるか、IME 入力で打鍵音が鳴るか。

## 2026-11-28 実機フィードバック対応（2回目）

- 実機の指摘: 釣り竿・エンダーパール・エンチャント瓶・ウィンドチャージ・ハサミの音が変。チェストの開閉音が二重。
- 原因: アイテム規則の部分一致（"chicken" がスポーンエッグやレコードに一致、"iron" がゴーレムのスポーンエッグに一致など）と、道具用の汎用金属音の割り当て。コンテナ画面の音とバニラのブロック音の重複。
- 変更: アイテム規則を一致方法つきの表（完全・前方・後方）に作り直し、PrismarineJS minecraft-data の bedrock 1.26.60 items.json の全 2080 件を監査（ブロック以外 752 件の割り当てを確認）。釣り竿=木、エンダーパール/アイ=エンダーマンのテレポート音、エンチャント瓶=経験値オーブ、ウィンドチャージ=wind_charge.burst、ハサミ=羊毛を刈る音。チェスト・エンダーチェスト・バレル・シュルカーボックスでは画面の開閉音を鳴らさず、その他のコンテナは random.pop2。
- ビルド・テスト: sounds_tests 1299 checks, 0 failed。Sounds.dll ビルド成功。
- 配置: 上記インスタンスへ配置し SHA-256 一致。差し替え前は mod-backups\Sounds\Sounds-before-itemfix-*.dll。
- ゲーム内確認: 実施済み（OK）。

## 2026-11-28 釣り竿音の修正と v1.0.0 公開

- 実機の指摘: 釣り竿の音が不自然。
- 変更: 釣り竿の音をバニラの投げ音（`random.bow` 音量 0.20、音程 0.60）に変更（コミット `3452a8c`）。
- ビルド・テスト: `sounds_tests` 1299 checks, 0 failed。`Sounds.dll` ビルド成功（SHA-256: `a240b6dd0c885c88...`）。
- 配置・実機確認: `マイ1.26.60.05インスタンス` へ配置し SHA-256 一致（差し替え前は `mod-backups\Sounds\Sounds-before-fishingrod-*.dll`）。ゲーム内確認 OK。
- 公開: `sh-ayu/Sounds` を公開リポジトリとして作成し、`v1.0.0` リリースを公開。
