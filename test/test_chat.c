/* The message list: views, dropping old messages and staying on the message being read.
 * cc -O2 -I. test/test_chat.c chat.c mesh.c crypto.c -o tm && ./tm */
#include "chat.h"

#include <stdio.h>
#include <string.h>

static int failed;
#define CHECK(x) \
    do { \
        if(!(x)) failed++, printf("FAILED line %d: %s\n", __LINE__, #x); \
    } while(0)

static MeshChannel public_channel, quiet;
static uint32_t next_id = 1;
static Chat chat;

static void add(const MeshChannel* channel) {
    MeshPacket m = {.id = next_id++, .channel = channel};
    snprintf(m.text, sizeof(m.text), "ann: %u", (unsigned)m.id);
    chat_add(&chat, &m, -90, 12, 34);
}

int main(void) {
    mesh_channel_public(&public_channel);
    mesh_channel_hashtag("quiet", &quiet);
    CHECK(!chat_shown(&chat));

    /* a busy channel does not push out a quiet one */
    for(int i = 0; i < 3; i++) add(&quiet); /* ids 1..3 */
    for(int i = 0; i < 300; i++) add(&public_channel); /* ids 4..303 */
    CHECK(chat.count == CHAT_MAX);
    CHECK(chat_count(&chat, "#quiet") == 3 && chat_count(&chat, "Public") == CHAT_MAX - 3);
    CHECK(chat_shown(&chat)->id == 303);

    /* each view has only its own messages */
    chat_open(&chat, "#quiet");
    CHECK(chat_shown(&chat)->id == 3);
    chat_scroll(&chat, true, 4);
    chat_scroll(&chat, true, 4);
    chat_scroll(&chat, true, 4); /* already at the oldest */
    CHECK(chat_shown(&chat)->id == 1);
    add(&public_channel); /* 304 */
    CHECK(chat_shown(&chat)->id == 1);
    add(&quiet); /* 305 */
    CHECK(chat_shown(&chat)->id == 1);
    chat_open(&chat, "#none");
    CHECK(!chat_shown(&chat));

    /* reading in the middle of a full list: the message stays until it is dropped itself */
    chat_open(&chat, "");
    CHECK(chat_shown(&chat)->id == 305);
    for(int i = 0; i < 5; i++) chat_scroll(&chat, true, 4);
    uint32_t reading = chat_shown(&chat)->id;
    for(int i = 0; i < 80; i++) add(&public_channel);
    CHECK(chat_shown(&chat)->id == reading);
    for(int i = 0; i < 300; i++) {
        add(&public_channel);
        CHECK(chat_shown(&chat) != NULL);
    }
    /* long message: lines first, then the next message */
    chat_open(&chat, "Public");
    uint32_t newest = chat_shown(&chat)->id;
    chat.lines = 6;
    chat_scroll(&chat, true, 4);
    chat_scroll(&chat, true, 4);
    CHECK(chat.line == 2 && chat_shown(&chat)->id == newest);
    chat_scroll(&chat, true, 4);
    CHECK(chat.line == 0 && chat_shown(&chat)->id == newest - 1);

    /* a repeat is counted, not added */
    MeshPacket again = {.id = newest, .channel = &public_channel, .text = "x"};
    size_t before = chat.count;
    chat_add(&chat, &again, -90, 12, 35);
    CHECK(chat.count == before && chat.messages[0]->heard == 2);

    while(chat.count) {
        chat_drop(&chat);
        CHECK(!chat_count(&chat, chat.view) || chat_shown(&chat));
    }
    chat_clear(&chat);
    puts(failed ? "FAILED" : "all chat checks passed");
    return failed != 0;
}
