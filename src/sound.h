#ifndef SOUND_H
#define SOUND_H

/* 効果音。音はパルス波（チャンネル1）だけを使う。 */
void sound_init(void);
void sound_push(void);   /* マスを押した */
void sound_undo(void);   /* 1手戻した */
/* 揃った・失敗したときの短い節。鳴り終わるまで（20フレームほど）戻らない。 */
void sound_clear(void);
void sound_over(void);

#endif
