/* Channel keys and decryption. The packets were made with Python's cryptography library,
 * the #test key is the example in MeshCore's own documentation.
 * cc -O2 -I. test/test_channels.c mesh.c crypto.c -o tc && ./tc */
#include "mesh.h"

#include <stdio.h>
#include <string.h>

static int failed;
#define CHECK(x) \
    do { \
        if(!(x)) failed++, printf("FAILED line %d: %s\n", __LINE__, #x); \
    } while(0)

static size_t unhex(const char* s, uint8_t* out) {
    size_t n = 0;
    unsigned v;
    for(; sscanf(s, "%2x", &v) == 1; s += 2) out[n++] = v;
    return n;
}

int main(void) {
    uint8_t key[16], in_test[64], in_public[64];
    unhex("9cd8fcf22a47333b591d96a2b848b73f", key);
    size_t test_len = unhex(
        "1502aabbd92ec04aeff0bbe426a843f1b07dd90d4b65577af6fea94a14a33cd4e35534685638c8", in_test);
    size_t public_len = unhex("1502aabb118df82871f91ea696af56939073af670cf7b9", in_public);

    MeshChannel c[3];
    MeshPacket m;
    mesh_channel_public(&c[0]);
    CHECK(mesh_channel_hashtag("#c634", &c[1])); /* same hash byte as #test, other key */
    CHECK(mesh_channel_hashtag("test", &c[2]));
    CHECK(!strcmp(c[2].name, "#test"));
    CHECK(!memcmp(c[2].key, key, 16));
    CHECK(c[1].hash == c[2].hash);

    CHECK(mesh_parse(in_test, test_len, c, 3, &m));
    CHECK(m.channel == &c[2] && !strcmp(m.text, "dan: hello from the mesh"));
    CHECK(mesh_parse(in_public, public_len, c, 3, &m));
    CHECK(m.channel == &c[0] && !strcmp(m.text, "ann: hi"));
    /* unknown channel, and one that only shares the hash byte: still a packet, but unread */
    CHECK(mesh_parse(in_test, test_len, c, 2, &m));
    CHECK(m.type == MeshGroupText && !m.channel && !m.text[0]);
    /* damaged message */
    in_test[20] ^= 1;
    CHECK(mesh_parse(in_test, test_len, c, 3, &m) && !m.channel);

    MeshChannel x;
    CHECK(!mesh_channel_hashtag("", &x));
    CHECK(!mesh_channel_hashtag("#", &x));
    CHECK(!mesh_channel_hashtag("a\"b", &x));
    CHECK(mesh_channel_hashtag("123456789012345678901234567890", &x));
    CHECK(!mesh_channel_hashtag("1234567890123456789012345678901", &x));
    CHECK(mesh_channel_hashtag("Test", &x) && memcmp(x.key, key, 16)); /* case matters */

    puts(failed ? "FAILED" : "all channel checks passed");
    return failed != 0;
}
