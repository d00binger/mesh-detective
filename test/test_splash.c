/* Host test for the start-up animation. With "dump", writes every 50 ms frame to stdout as XBM bytes. */
#include "splash.h"

#include <stdio.h>
#include <string.h>

static int on(const uint8_t* f, int x, int y) {
    return f[y * (SPLASH_WIDTH / 8) + x / 8] >> (x % 8) & 1;
}

static int count(const uint8_t* f) {
    int n = 0;
    for(int y = 0; y < SPLASH_HEIGHT; y++)
        for(int x = 0; x < SPLASH_WIDTH; x++) n += on(f, x, y);
    return n;
}

int main(int argc, char** argv) {
    static uint8_t f[SPLASH_BYTES + 16], last[SPLASH_BYTES];
    int dump = argc > 1 && !strcmp(argv[1], "dump");
    int failed = 0;
    for(uint32_t ms = 0; ms <= SPLASH_MS; ms += 50) {
        memset(f, 0xA5, sizeof(f));
        splash_render(f, ms);
        for(int i = SPLASH_BYTES; i < SPLASH_BYTES + 16; i++) failed |= f[i] != 0xA5;
        if(dump) fwrite(f, 1, SPLASH_BYTES, stdout);
    }
    if(dump) return 0;
    if(failed) printf("FAIL: wrote past the end of the picture\n");

    /* first: only the small M, left and right halves alike */
    splash_render(f, 0);
    int small = count(f), uneven = 0;
    for(int y = 0; y < SPLASH_HEIGHT; y++)
        for(int x = 0; x < 64; x++) uneven += on(f, x, y) != on(f, 127 - x, y);
    if(!small || uneven) failed = 1, printf("FAIL: first picture (%d on, %d uneven)\n", small, uneven);

    /* last: much bigger, and standing still */
    splash_render(last, SPLASH_MS);
    splash_render(f, SPLASH_MS - 200);
    if(count(last) < 5 * small) failed = 1, printf("FAIL: the M did not grow\n");
    if(memcmp(f, last, SPLASH_BYTES)) failed = 1, printf("FAIL: the end is not still\n");
    if(!failed) printf("ok\n");
    return failed;
}
