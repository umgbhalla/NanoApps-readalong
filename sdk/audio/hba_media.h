#ifndef HBA_MEDIA_H
#define HBA_MEDIA_H
#include "../hb_background.h"
#include "../hb_keys.h"

/* Private resident -> loaded audiod only. Caller zero distinguishes this
 * from surface messages. owner carries the current foreground ID. */
enum { HBA_KEY_QUERY = 0x4b455951, HBA_KEY_ACTION = 0x4b455941 };

void hba_worker_power_init(hb_shared_t *resident);
int hba_worker_media(unsigned code, const hb_bg_cue_t *cues, unsigned count);
#endif
