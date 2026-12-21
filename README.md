# gbc-lights-puzzle

AI に遊ばせるための、ゲームボーイカラー専用（ヘッダ $C0）の色合わせパズル。マスを押すとそのマスと上下左右の色が 赤→緑→青 と進み、全マスを同じ色にすればクリア。

ルールは [docs/rules.md](docs/rules.md)。

## 作る

[GBDK-2020](https://github.com/gbdk-2020/gbdk-2020) 4.5.0 で作る。リリースの `gbdk-linux64.tar.gz`（macOS は `gbdk-macos-*.tar.gz`）を展開し、その場所を `GBDK_HOME` に渡す。

```bash
make GBDK_HOME=/opt/gbdk   # build/lights.gbc ができる
make test                  # 盤と最短手数の計算を、パソコンの C コンパイラで確かめる
```

ROM はリポジトリに入れない。CI（GitHub Actions）の成果物 `lights-gbc` からも取れる。

`make VERSION=v0.1.0` のように版を渡すと、タイトル画面の左下に出る（省略すると `DEV`）。版を変えたら `make clean` してから作る。

## リリース

GitHub の [Releases](https://github.com/canpok1/gbc-lights-puzzle/releases) から `lights-puzzle-<版>.gbc` をダウンロードすれば、すぐに遊べる。

リリースするには、`v*` 形式のタグ（`v0.1.0` など）を push するか、GitHub のリリースの画面で新しいタグを作ってリリースする。どちらでもタグが push されるので、`release.yml` がテストを通してから ROM を作り、Release に添付する。

- タグの push で Release が無ければ、遊び方（`.github/release-notes.md`）と前のタグからの PR の一覧を本文にして作る
- 画面で先に Release を作ったときは、その Release に ROM を添付するだけで、本文は書き換えない

## 動かす

GBC に対応したエミュレータで `build/lights.gbc` を開く。[game-emulator](https://github.com/canpok1/game-emulator) なら次のとおり。

```bash
game-emulator build/lights.gbc
game-emulator headless -stop-frame 120 -screenshot-frames 120 -screenshot-dir . build/lights.gbc
```

## ファイル

| ファイル | 中身 |
|---|---|
| `src/board.c` | 盤と、押したときの色の変わり方 |
| `src/solver.c` | 最短手数の計算（mod 3 の連立方程式。全マス同じ色にするゴールと、模様に合わせるゴール） |
| `src/puzzle.c` | ランダムな面（模様合わせの面も）を作る |
| `src/play.c` | 1面を遊ぶ画面 |
| `src/menu.c` | モードと面を選ぶ画面 |
| `src/levels.c` | エンドレス・最短チャレンジの面ごとの大きさと手数、記録の上位3つ |
| `src/save.c` `src/save_format.c` | 電池付き RAM への保存と、その中身の形 |
| `src/sound.c` | 効果音 |
| `src/music.c` | BGM（曲のデータも自作） |
| `src/progress.c` | ステージの進み具合（クリア・星・ワールドが開くか） |
| `src/stage_table.c` `src/stages_data.c` | ステージの最短手数と盤（盤は `tools/gen_stages.c` が作る） |
| `src/gfx.c` `src/tiles.c` `src/font.c` | 画面の描き方とタイルの絵・フォント（どれも自作） |
| `tests/test_logic.c` | GB に依存しない部分のテスト |

## ライセンス

GBDK-2020 のライブラリは GPLv2 にリンク例外が付いたもので、作った ROM に GPL はかからない。
