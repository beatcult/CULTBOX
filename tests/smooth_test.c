/* SPDX-License-Identifier: GPL-3.0-only */
/* The filter knobs glide: cutoff, reso and drive (PLVKS), cutoff and reso (DUBMARINE) never jump when a knob is turned. */
#include <stdio.h>
#include <string.h>
#include <math.h>
#include "../firmware/src/polivoks.c"
#include "../firmware/src/dubsiren.c"
static int fails;
#define CHECK(c, m) do { if (!(c)) { printf("FAIL %s\n", m); fails++; } else printf("ok   %s\n", m); } while (0)
static uint32_t pst[POLIVOKS_BANK_BYTES / 4], dst[DUBSIREN_BANK_BYTES / 4];
static int32_t o[128];
static polivoks_bank_t *P = (polivoks_bank_t *)pst;
static dubsiren_bank_t *D = (dubsiren_bank_t *)dst;
static void pblock(unsigned n) { while (n--) { memset(o, 0, sizeof o); polivoks_bank_render(P, o); } }
static void dblock(unsigned n) { while (n--) { memset(o, 0, sizeof o); dubsiren_render(D, o); } }

/* turn a knob by `step` and follow a state variable block by block: it must move one way, stay short of the
 * target, take small steps (no more than a fifth of the jump per 128 samples) and arrive within ~150 ms */
static int glides(float *v, float from, float to, void (*blk)(unsigned))
{
    float prev = from, jump = to - from, big = 0.0f;
    int ok = 1;
    for (int i = 0; i < 80; ++i) {                       /* 80 blocks = 232 ms */
        blk(1);
        float d = *v - prev;
        if ((jump > 0 && d < -1e-9f) || (jump < 0 && d > 1e-9f)) ok = 0;              /* never backwards */
        if ((jump > 0 && *v > to + 1e-6f) || (jump < 0 && *v < to - 1e-6f)) ok = 0;   /* never past it */
        if (fabsf(d) > big) big = fabsf(d);
        prev = *v;
    }
    return ok && big <= 0.2f * fabsf(jump) + 1e-6f && *v == to;
}

int main(void)
{
    /* PLVKS: a held note, then a fast spin of the cutoff (8 clicks), then a single click, up and down */
    polivoks_bank_init(P); polivoks_bank_set(P, POLIVOKS_CUTOFF, 40); polivoks_bank_note(P, 48, 100, 0);
    pblock(20);
    polivoks_bank_set(P, POLIVOKS_CUTOFF, 48);
    CHECK(glides(&P->cut_s, 40 * (1.0f / 127.0f) * 9.0f, 48 * (1.0f / 127.0f) * 9.0f, pblock), "PLVKS cutoff: +8 clicks glides");
    polivoks_bank_set(P, POLIVOKS_CUTOFF, 47);
    CHECK(glides(&P->cut_s, 48 * (1.0f / 127.0f) * 9.0f, 47 * (1.0f / 127.0f) * 9.0f, pblock), "PLVKS cutoff: -1 click glides");
    polivoks_bank_set(P, POLIVOKS_RESO, 120);
    CHECK(glides(&P->res_s, 78 * (1.0f / 127.0f), 120 * (1.0f / 127.0f), pblock), "PLVKS reso glides");
    polivoks_bank_set(P, POLIVOKS_DRIVE, 20);
    CHECK(glides(&P->drv_s, 70 * (1.0f / 127.0f), 20 * (1.0f / 127.0f), pblock), "PLVKS drive glides");

    /* an idle voice has not been gliding: the first note starts where the knobs are */
    polivoks_bank_init(P);
    polivoks_bank_set(P, POLIVOKS_CUTOFF, 100); polivoks_bank_set(P, POLIVOKS_RESO, 5); polivoks_bank_set(P, POLIVOKS_DRIVE, 100);
    polivoks_bank_note(P, 60, 100, 0);
    CHECK(P->cut_s == P->cut_t && P->res_s == P->res_t && P->drv_s == P->drv_t, "PLVKS: the first note starts from the knobs");
    polivoks_bank_init(P);
    CHECK(P->cut_s == P->cut_t && P->res_s == P->res_t && P->drv_s == P->drv_t, "PLVKS: init starts from the knobs");

    /* DUBMARINE */
    dubsiren_init(D); dubsiren_set(D, SIREN_CUTOFF, 60); dubsiren_note(D, 60, 100);
    dblock(20);
    dubsiren_set(D, SIREN_CUTOFF, 68);
    CHECK(glides(&D->cut_s, 60 * (1.0f / 127.0f) * 7.3219f, 68 * (1.0f / 127.0f) * 7.3219f, dblock), "DUBMARINE cutoff: +8 clicks glides");
    dubsiren_set(D, SIREN_RESO, 100);
    CHECK(glides(&D->res_s, 26 * (1.0f / 127.0f), 100 * (1.0f / 127.0f), dblock), "DUBMARINE reso glides");
    dubsiren_init(D);
    dubsiren_set(D, SIREN_CUTOFF, 120); dubsiren_set(D, SIREN_RESO, 90);
    dubsiren_note(D, 60, 100);
    CHECK(D->cut_s == D->cut_t && D->res_s == D->res_t, "DUBMARINE: the first note starts from the knobs");

    printf(fails ? "%d FAILED\n" : "all passed\n", fails);
    return fails != 0;
}
