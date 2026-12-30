/* Host test with a MODELLED discriminator signal, not real radio data.
 * cc -O2 -I.. test_detector.c ../detector.c -lm -o /tmp/t && /tmp/t */
#include "detector.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>

#define BW 62500.0

static double gauss(void) {
    double u = (rand() + 1.0) / (RAND_MAX + 2.0), v = (rand() + 1.0) / (RAND_MAX + 2.0);
    return sqrt(-2 * log(u)) * cos(6.283185307179586 * v);
}

/* Returns how many preambles of `sf` were reported; *other counts the wrong SF. */
static int run(int sf, int symbols, double offset, double noise, int* other) {
    Detector d;
    detector_reset(&d);
    int hits = 0;
    double t_sym = (1 << sf) / BW * 1e6, phase = rand() % (int)t_sym;
    int quiet = 600, sig = (int)(symbols * t_sym / DETECTOR_SAMPLE_US);
    for(int i = 0; i < quiet + sig + quiet; i++) {
        double f = gauss() * 40000;
        if(i >= quiet && i < quiet + sig) {
            double x = fmod((i - quiet) * (double)DETECTOR_SAMPLE_US + phase, t_sym) / t_sym;
            f = (x - 0.5) * BW - offset + gauss() * noise;
        }
        int r = detector_push(&d, f > 0);
        if(r == sf) hits++;
        else if(r) (*other)++;
    }
    return hits;
}

int main(void) {
    srand(1);
    const double offsets[] = {0, 8000, -17000}, noises[] = {0, 5000, 10000, 15000, 20000};
    int failures = 0;
    for(int sf = 7; sf <= 8; sf++)
        for(int o = 0; o < 3; o++)
            for(int k = 0; k < 5; k++) {
                int found = 0, other = 0, dup = 0;
                for(int trial = 0; trial < 200; trial++) {
                    int h = run(sf, 16, offsets[o], noises[k], &other);
                    found += h > 0;
                    dup += h > 1;
                }
                printf("SF%d offset %6.0f noise %5.0f: %3d/200 found, %d repeated, %d wrong SF\n",
                       sf, offsets[o], noises[k], found, dup, other);
                if(noises[k] <= 5000 && (found < 198 || other)) failures++;
            }
    Detector d;
    detector_reset(&d);
    long false_hits = 0, n = 3600L * 1000000 / DETECTOR_SAMPLE_US;
    for(long i = 0; i < n; i++) false_hits += detector_push(&d, rand() & 1) != 0;
    printf("noise only, 1 simulated hour: %ld false detections\n", false_hits);
    printf(failures || false_hits ? "FAIL\n" : "PASS\n");
    return failures || false_hits;
}
