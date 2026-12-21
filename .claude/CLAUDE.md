- 日本語で回答してください。

## プロジェクト概要

gbc-lights-puzzle は AI に遊ばせるための、自作のゲームボーイカラー専用パズル。C と GBDK-2020 で書く。ルールは [docs/rules.md](../docs/rules.md)、作り方は [README.md](../README.md)。

## 守ること

- ROM（`build/` の成果物）はコミットしない。市販のゲームの素材を使わない。タイル・フォント・音は自作する
- ルールや画面を変えたら [docs/rules.md](../docs/rules.md) も直す
- `src/` の GB に依存しないファイル（board・solver・rng・puzzle など）は `<gb/...>` を読み込まない。`make test` でパソコンからテストする
- コミット前に `make` と `make test` を通す。動きは [game-emulator](https://github.com/canpok1/game-emulator) の画面なしモードで画面を撮って確かめる
- main に直接コミットせず、作業ブランチを切って PR を出す。PR は小さく分ける。CI が通り自己レビュー（`/code-review`）で指摘に対応したら、Claude がマージしてよい（k 決定）
- Issue・PR・コメントの本文は日本語で書く
