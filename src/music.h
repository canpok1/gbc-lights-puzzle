#ifndef MUSIC_H
#define MUSIC_H

#include <stdint.h>

/* BGM。メロディはパルス波のチャンネル2、ベースは波形メモリのチャンネル3で鳴らす。
   効果音はチャンネル1と4を使うので、BGM と重なっても消し合わない。 */
#define MUSIC_TITLE 0
#define MUSIC_PLAY 1
#define MUSIC_NONE 0xFF

/* sound_init のあとに1回呼ぶ。VBlank 割り込みで曲を進める。 */
void music_init(void);
/* 曲を最初から鳴らす。同じ曲が鳴っていれば何もしない。 */
void music_play(uint8_t song);
void music_stop(void);

#endif
