#ifndef HB_RESUME_H
#define HB_RESUME_H
#include "hb_service.h"

#define HB_RESUME_V1 0x314d5352u
enum { HB_RESUME_LOAD, HB_RESUME_SAVE };
typedef struct {
    uint32_t op, seq;
    int32_t ms, duration_ms;
    const char *book;       /* 1..63 bytes */
    const char *edition;    /* original audio SHA-256, 64 lowercase hex digits */
} hb_resume_t;

/* UI only. LOAD is an explicit disk request, even on a cold service. */
static inline int hb_resume(hb_resume_t *m)
{
    return hb_service_call(HB_RESUME_V1, m, sizeof *m);
}
#endif
