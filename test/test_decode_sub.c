/* Decode Flipper RAW .sub captures with the same C code the app uses.
 * cc -O2 -I. test/test_decode_sub.c lora.c mesh.c crypto.c -lm -o decode_sub && ./decode_sub cap_*.sub
 * Put # channels to read in front: ./decode_sub '#test' cap_*.sub */
#include "lora.h"
#include "mesh.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static uint16_t w[400000];

int main(int argc, char** argv) {
    int bad = 0;
    static MeshChannel channels[32];
    size_t channel_count = 1;
    mesh_channel_public(&channels[0]);
    for(int a = 1; a < argc; a++) {
        if(argv[a][0] == '#') {
            if(channel_count == 32 || !mesh_channel_hashtag(argv[a], &channels[channel_count++]))
                return fprintf(stderr, "cannot use channel %s\n", argv[a]), 2;
            continue;
        }
        FILE* f = fopen(argv[a], "r");
        if(!f) return perror(argv[a]), 2;
        size_t n = 0;
        char tok[64];
        bool raw = false;
        while(fscanf(f, "%63s", tok) == 1) {
            if(strchr(tok, ':')) raw = !strcmp(tok, "RAW_Data:");
            else if(raw) {
                long v = atol(tok);
                for(long d = labs(v); d && n < 400000; ) {
                    long part = d > 0x7FFF ? 0x7FFF : d;
                    w[n++] = part | (v > 0 ? PULSE_LEVEL : 0);
                    d -= part;
                }
            }
        }
        fclose(f);
        LoraPacket p;
        /* feed it the way the app does: a growing capture */
        size_t have = 0, us = 0;
        int calls = 0;
        LoraStatus r = LoraNeedMore;
        uint32_t need = 0;
        while(r == LoraNeedMore) {
            while(have < n && us < need) us += (w[have++] & PULSE_MAX);
            r = lora_decode(w, have, &p);
            calls++;
            if(have == n) break;
            need = p.need_us;
        }
        const char* st[] = {"INCOMPLETE", "NO PACKET", "CRC FAIL", "CRC OK"};
        printf("%s: %s len=%u CR4/%u (%zu words, %d calls)\n", argv[a], st[r], p.len, 4 + p.cr, have, calls);
        for(int i = 0; i < p.len; i++) printf("%02x", p.data[i]);
        puts("");
        MeshPacket m;
        if(r == LoraOk && mesh_parse(p.data, p.len, channels, channel_count, &m)) {
            char s[MESH_TEXT_MAX];
            mesh_ascii(m.text, s, sizeof(s));
            if(m.channel) printf("  %s:", m.channel->name);
            printf("  %s hops=%u node_type=%u text='%s' screen='%s'\n", mesh_type_name(m.type), m.hops, m.node_type, m.text, s);
        }
        bad += r != LoraOk;
    }
    return bad;
}
