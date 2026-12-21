#include <string.h>
#include "save_format.h"

static const char magic[4] = {'L', 'G', 'T', '3'};

static uint8_t checksum(const SaveData *d)
{
    const uint8_t *p = (const uint8_t *)d;
    uint8_t len = (uint8_t)((const uint8_t *)&d->sum - p);
    uint8_t s = 0;
    while (len-- != 0) {
        s += *p++;
    }
    return s;
}

void save_reset(SaveData *d)
{
    uint8_t i;
    for (i = 0; i != 4; i++) {
        d->magic[i] = magic[i];
    }
    d->version = SAVE_VERSION;
    d->generation = 0;
    progress_init(&d->progress);
    for (i = 0; i != RECORD_COUNT; i++) {
        d->endless[i] = 0;
        d->challenge[i] = 0;
        d->pattern[i] = 0;
    }
    save_seal(d);
}

void save_seal(SaveData *d)
{
    d->sum = checksum(d);
}

uint8_t save_valid(const SaveData *d)
{
    uint8_t i;
    for (i = 0; i != 4; i++) {
        if (d->magic[i] != magic[i]) {
            return 0;
        }
    }
    return d->version == SAVE_VERSION && d->sum == checksum(d);
}

uint8_t save_pick(const SaveData *slot0, const SaveData *slot1)
{
    uint8_t ok0 = save_valid(slot0);
    uint8_t ok1 = save_valid(slot1);
    if (ok0 && ok1) {
        /* 一周しても比べられるよう、差が 128 未満なら slot1 のほうが新しいとする */
        uint8_t diff = slot1->generation - slot0->generation;
        return (diff != 0 && diff < 128) ? 1 : 0;
    }
    if (ok0) {
        return 0;
    }
    if (ok1) {
        return 1;
    }
    return SAVE_NONE;
}

/* 版1の並び（模様合わせの記録が無い） */
typedef struct {
    char magic[4];
    uint8_t version;
    uint8_t generation;
    Progress progress;
    uint16_t endless[RECORD_COUNT];
    uint16_t challenge[RECORD_COUNT];
    uint8_t sum;
} SaveDataV1;

static uint8_t sum_bytes(const uint8_t *p, uint8_t len)
{
    uint8_t s = 0;
    while (len-- != 0) {
        s += *p++;
    }
    return s;
}

void save_decode(const uint8_t *raw, SaveData *out)
{
    SaveDataV1 v1;
    uint8_t i;
    memcpy(out, raw, sizeof *out);
    if (save_valid(out)) {
        return;
    }
    memcpy(&v1, raw, sizeof v1);
    if (memcmp(v1.magic, magic, 4) == 0 && v1.version == 1 &&
        v1.sum == sum_bytes((const uint8_t *)&v1, (uint8_t)((const uint8_t *)&v1.sum - (const uint8_t *)&v1))) {
        save_reset(out);
        out->generation = v1.generation;
        out->progress = v1.progress;
        for (i = 0; i != RECORD_COUNT; i++) {
            out->endless[i] = v1.endless[i];
            out->challenge[i] = v1.challenge[i];
        }
        save_seal(out);
        return;
    }
    out->magic[0] = 0;
}
