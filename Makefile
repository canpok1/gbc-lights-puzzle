# GBDK-2020 の置き場所。違うところに入れたら make GBDK_HOME=... で指定する。
GBDK_HOME ?= /opt/gbdk
LCC = $(GBDK_HOME)/bin/lcc

ROM = build/lights.gbc
SRCS = $(wildcard src/*.c)
OBJS = $(patsubst src/%.c,build/%.o,$(SRCS))

# -Wm-yC: GBC 専用（ヘッダ $0143 = $C0）
# -Wm-yt0x1B -Wm-ya1: MBC5＋RAM＋電池、RAM 1 バンク（8KB）
# -Wm-yn: ヘッダのタイトル
# タイトル画面に出す版。リリースではタグ（v0.1.0 など）を渡す。画面のフォントは大文字だけなので大文字にする
VERSION ?= dev
VERSION_UPPER = $(shell echo '$(VERSION)' | tr '[:lower:]' '[:upper:]')

LCCFLAGS = -Wa-l -Wl-m -DVERSION_NAME=$(VERSION_UPPER)
LINKFLAGS = -Wm-yC -Wm-yt0x1B -Wm-ya1 -Wm-yn"LIGHTS3"

# パソコンで動かすテストに入れる、GB に依存しないファイル
LOGIC_SRCS = src/board.c src/solver.c src/rng.c src/puzzle.c src/progress.c src/stages.c src/stage_table.c src/stages_data.c src/levels.c src/save_format.c

.PHONY: all test clean stages

all: $(ROM)

build/%.o: src/%.c src/*.h | build
	$(LCC) $(LCCFLAGS) -c -o $@ $<

$(ROM): $(OBJS)
	$(LCC) $(LCCFLAGS) $(LINKFLAGS) -o $@ $(OBJS)

build:
	mkdir -p build

build/test_logic: tests/test_logic.c $(LOGIC_SRCS) src/*.h | build
	cc -O2 -Wall -Wextra -Werror -o $@ tests/test_logic.c $(LOGIC_SRCS)

test: build/test_logic
	./build/test_logic

# ステージの盤（src/stages_data.c）を作り直す。src/stage_table.c の手数を変えたときに使う
stages: | build
	cc -O2 -Wall -Wextra -Werror -o build/gen_stages tools/gen_stages.c src/board.c src/solver.c src/rng.c src/puzzle.c src/stage_table.c
	./build/gen_stages > src/stages_data.c

clean:
	rm -rf build
