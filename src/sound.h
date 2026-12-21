#ifndef SOUND_H
#define SOUND_H

/* 効果音。パルス波のチャンネル1と、ノイズのチャンネル4を使う（2と3は BGM）。 */
void sound_init(void);
void sound_push(void);   /* マスを押した */
void sound_undo(void);   /* 1手戻した */
void sound_move(void);   /* カーソルを動かした */
void sound_select(void); /* メニューで決めた */
/* 揃った・失敗したときの短い節。鳴り終わるまで（20フレームほど）戻らない。 */
void sound_clear(void);
void sound_over(void);

#endif
