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
    progress_init(&d->progress);
    for (i = 0; i != RECORD_COUNT; i++) {
        d->endless[i] = 0;
        d->challenge[i] = 0;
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
