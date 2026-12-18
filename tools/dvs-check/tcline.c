/* Timeline of Mixxx's xwax decoder over a raw DJM-T1 capture (6ch S24_3LE,
   48 kHz, as dvs-capture.sh records it). See README.md.
   usage: tcline file.raw pair(0|1) [serato_2a|serato_2b|...]  -> every 0.5 s:
   time, level, pitch, position (ms or -1), valid share of the half-second.
   SPDX-License-Identifier: GPL-3.0-only (it links xwax, GPL v3; the rest of
   this repository is MIT) */
#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include "timecoder.h"
int main(int argc, char **argv) {
    int pair = argc > 2 ? atoi(argv[2]) : 0; const char *def = argc > 3 ? argv[3] : "serato_2a";
    FILE *fp = fopen(argv[1], "rb"); if (!fp) { perror(argv[1]); return 1; }
    fseek(fp, 0, SEEK_END); long n = ftell(fp); fseek(fp, 0, SEEK_SET);
    unsigned char *b = malloc(n); fread(b, 1, n, fp); fclose(fp);
    size_t frames = n / 18; short *s = malloc(frames * 4);
    for (size_t i = 0; i < frames; i++) for (int c = 0; c < 2; c++) {
        unsigned char *p = b + i * 18 + 3 * (pair * 2 + c);
        int v = p[0] | p[1] << 8 | p[2] << 16; if (v & 0x800000) v -= 0x1000000;
        s[i * 2 + c] = (short)(v >> 8);
    }
    struct timecoder tc;
    timecoder_init(&tc, timecoder_find_definition(def, "/tmp"), 1.0, 48000, false, false);
    const int blk = 480; int per = 50, k = 0, valid = 0; double e = 0; int lastpos = -1;
    for (size_t i = 0; i + blk <= frames; i += blk) {
        timecoder_submit(&tc, s + i * 2, blk);
        for (int j = 0; j < blk * 2; j++) e += (double)s[i*2+j] * s[i*2+j];
        int pos = timecoder_get_position(&tc, NULL); if (pos != -1) { valid++; lastpos = pos; }
        if (++k == per) {
            double db = 10 * log10(e / (per * blk * 2) / (32768.0 * 32768.0) + 1e-12);
            printf("%5.1fs  %6.1f dB  pitch %+6.3f  pos %7d  valid %2d/%d\n",
                   (i + blk) / 48000.0, db, timecoder_get_pitch(&tc), lastpos, valid, per);
            k = 0; valid = 0; e = 0; lastpos = -1;
        }
    }
    return 0;
}
