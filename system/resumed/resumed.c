#include "hb_sdk.h"
#include "hb_resume.h"
#include <stddef.h>

/* 39A10023, little endian. Keep the full identity in both copies. The
 * hash in the filename is only an index, never a match criterion. */
typedef struct {
    uint32_t magic, caller;
    char book[64], edition[64];
    uint32_t seq;
    int32_t ms;
    uint32_t check;
} record_t;
_Static_assert(sizeof(record_t) == 148, "resume format");

static uint32_t checksum(const void *p, unsigned n)
{
    const unsigned char *s = p;
    uint32_t h = 2166136261u;
    while (n--) h = (h ^ *s++) * 16777619u;
    return h;
}

static int read_slot(const char *path, const record_t *key, record_t *out)
{
    struct { record_t r; char extra; } buf;
    if (hb_fs_read(path, &buf, sizeof(record_t)+1) != sizeof(record_t)) return 0;
    if (buf.r.check != checksum(&buf.r, offsetof(record_t, check)) || buf.r.ms < 0)
        return 0;
    for (unsigned i = 0; i < offsetof(record_t, seq); ++i)
        if (((const unsigned char *)key)[i] != ((const unsigned char *)&buf.r)[i])
            return 0;
    *out = buf.r;
    return 1;
}

static int resume_send(uint32_t caller, void *message)
{
    hb_resume_t *m = message;
    if (!caller || !m || !m->book || !*m->book || !m->edition ||
        m->duration_ms <= 0 || m->op > HB_RESUME_SAVE) return 0;
    record_t key = {.magic = HB_RESUME_V1, .caller = caller};
    for (unsigned i = 0; m->book[i]; ++i) {
        if (i >= sizeof key.book - 1) return 0;
        key.book[i] = m->book[i];
    }
    for (unsigned i = 0; i < sizeof key.edition; ++i) {
        char c = m->edition[i];
        if (!(c >= '0' && c <= '9') && !(c >= 'a' && c <= 'f')) return 0;
        key.edition[i] = c;
    }
    if (m->edition[64]) return 0;
    char path[] = "/Data/00000000.hb0";
    uint32_t hash = checksum(&key, offsetof(record_t, seq));
    for (unsigned i = 0; i < 8; ++i, hash >>= 4)
        path[13-i] = "0123456789abcdef"[hash & 15];
    record_t a, b;
    int va = read_slot(path, &key, &a);
    path[sizeof path - 2] = '1';
    int vb = read_slot(path, &key, &b);
    int latest_b = vb && (!va || (b.seq - a.seq - 1u) < 0x7fffffffu);
    record_t *latest = latest_b ? &b : &a;
    if (m->op == HB_RESUME_LOAD) {
        if ((!va && !vb) || latest->ms > m->duration_ms) return 0;
        m->seq = latest->seq;
        m->ms = latest->ms;
        return 1;
    }
    if (m->ms < 0 || m->ms > m->duration_ms) return 0;
    key.ms = m->ms;
    key.seq = va || vb ? latest->seq + 1u : 1u;
    key.check = checksum(&key, offsetof(record_t, check));
    path[sizeof path - 2] = va && !latest_b ? '1' : '0';
    if (!hb_fs_write(path, &key, sizeof key) || !read_slot(path, &key, &a) ||
        a.seq != key.seq || a.ms != key.ms) return 0;
    m->seq = key.seq;
    return 1;
}

static const hb_service_api_t api = {HB_RESUME_V1, sizeof api, resume_send};
const hb_service_api_t *payload_entry(hb_shared_t *host)
{
    if (!host || host->magic != HB_SHARED_MAGIC || host->version != HB_SHARED_VERSION)
        return 0;
    return &api;
}
