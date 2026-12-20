#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../../system/resumed/resumed.c"

static record_t slot[2];
static unsigned sizes[2], writes;
static int truncate_write;

uint32_t hb_fs_read(const char *path, void *p, uint32_t n)
{
    int i = path[strlen(path)-1] - '0';
    assert(i == 0 || i == 1);
    assert(n > sizeof(record_t));
    memcpy(p, &slot[i], sizeof slot[i]);
    return sizes[i];
}
bool hb_fs_write(const char *path, const void *p, uint32_t n)
{
    int i = path[strlen(path)-1] - '0';
    assert(i == 0 || i == 1);
    assert(n == sizeof(record_t));
    sizes[i] = truncate_write ? n-1 : n;
    memcpy(&slot[i], p, sizes[i]);
    ++writes;
    return true;
}

int main(void)
{
    hb_resume_t m = {.book = "foo", .duration_ms = 10000,
        .edition = "9afca93c5425a920dc8715fc0b3a77fde8e20016f7bf60809dbec94c881044ca"};
    assert(!resume_send(7, &m));
    m.op = HB_RESUME_SAVE;
    m.ms = 129;
    assert(resume_send(7, &m) && m.seq == 1);
    m.ms = 333;
    assert(resume_send(7, &m) && m.seq == 2);
    truncate_write = 1;
    m.ms = 999;
    assert(!resume_send(7, &m));
    m.op = HB_RESUME_LOAD;
    assert(resume_send(7, &m) && m.ms == 333 && m.seq == 2);
    /* Always return the same files, even for a colliding path. */
    assert(!resume_send(8, &m));
    m.book = "bar";
    assert(!resume_send(7, &m));
    m.book = "foo";
    const char *edition = m.edition;
    m.edition = "aafca93c5425a920dc8715fc0b3a77fde8e20016f7bf60809dbec94c881044ca";
    assert(!resume_send(7, &m));
    m.edition = edition;
    slot[1].seq = UINT32_MAX;
    slot[1].check = checksum(&slot[1], offsetof(record_t, check));
    truncate_write = 0;
    m.op = HB_RESUME_SAVE;
    m.ms = 501;
    assert(resume_send(7, &m) && !m.seq);
    m.op = HB_RESUME_LOAD;
    assert(resume_send(7, &m) && !m.seq && m.ms == 501);
    slot[0].ms ^= 1;
    assert(resume_send(7, &m) && m.ms == 333);
    ++sizes[1];
    assert(!resume_send(7, &m));
    m.op = HB_RESUME_SAVE;
    m.ms = 10001;
    assert(!resume_send(7, &m) && writes == 4);
    puts("PASS resume identity, alternation, torn/oversize/corrupt records, wrap, bounds");
}
