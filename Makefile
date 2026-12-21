# GBDK-2020 の置き場所。違うところに入れたら make GBDK_HOME=... で指定する。
GBDK_HOME ?= /opt/gbdk
LCC = $(GBDK_HOME)/bin/lcc

ROM = build/lights.gbc
SRCS = $(wildcard src/*.c)
OBJS = $(patsubst src/%.c,build/%.o,$(SRCS))

# -Wm-yC: GBC 専用（ヘッダ $0143 = $C0）
# -Wm-yt0x1B -Wm-ya1: MBC5＋RAM＋電池、RAM 1 バンク（8KB）
# -Wm-yn: ヘッダのタイトル
LCCFLAGS = -Wa-l -Wl-m
LINKFLAGS = -Wm-yC -Wm-yt0x1B -Wm-ya1 -Wm-yn"LIGHTS3"

# パソコンで動かすテストに入れる、GB に依存しないファイル
LOGIC_SRCS = src/board.c src/solver.c src/rng.c src/puzzle.c

.PHONY: all test clean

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

clean:
	rm -rf build
