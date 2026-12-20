#ifndef HBA_REFILL_H
#define HBA_REFILL_H

#include "hba_engine.h"

/* Called only from the serialized engine and the resident unload hook. */
int hba_worker_shutdown(void);
uint32_t hba_worker_ms(void);
void hba_worker_yield(void);
void hba_worker_log(const char *tag, uint32_t a, uint32_t b);

/* Trace breadcrumbs from code the pump thread may run (hba_engine_tick and
 * everything below it: RASEG, RAUND, RAPERF, RADEC, RAHWPOS, ...). The SDK
 * trace ring is single-writer, so once the worker is built in
 * (-DHBA_REFILL_WORKER, together with hba_worker.c in SRCS) they go through
 * hba_worker_log, which defers them to the UI-side drain while in the pump and
 * writes directly otherwise. Tags must be string literals. */
#if defined(HBA_REFILL_WORKER)
#define HBA_TRACE(tag, a, b) hba_worker_log((tag), (a), (b))
#else
#define HBA_TRACE(tag, a, b) hb_trace_log((tag), (a), (b))
#endif

#endif
