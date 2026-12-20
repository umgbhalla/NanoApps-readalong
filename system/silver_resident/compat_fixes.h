#ifndef NANO_COMPAT_FIXES_H
#define NANO_COMPAT_FIXES_H

#include <stdint.h>

/* 0 = stock bytes did not match (or opted out); 1 = applied; 2 = already applied. */
int hb_bluetooth_fix(void);
int hb_dock_fix(void);
void hb_dock_on_detach(void);
void hb_dock_ui_poll(void);
int hb_earpods_fix(void);
void hb_earpods_ui_poll(void);

/* btlog.c: Bluetooth flight recorder. 0 installed, 1 opted out (/Apps/Data/btlog.off),
 * 2 vtable slot mismatch, 3 no memory, 4 already installed. Observation only. */
int btlog_install(void);
unsigned int btlog_block(void);
/* A mark from our own code on the recorder's timeline (no-op until the recorder is installed). */
void btl_mark(const char *tag, uint32_t a, uint32_t b);

/* did_spoof.c: the Device-ID record the stack registers (vendor 0x004C, source Bluetooth SIG, like LibrePods'
 * "VendorID spoofing"). 0 patched, 1 stock bytes did not match, 2 logging only (default; /Apps/Data/did.on enables). */
int did_spoof_install(void);
unsigned did_spoof_calls(void);

/* aap_transport.c: the resident owns the AAP L2CAP channel. */
void hb_aap_init(void);
int hb_aap_poll(void);

/* aap_le.c: LE advertisement listener and scan control (state is hb_aap_state_t). */
void aap_le_attach(void *state);
void aap_le_poll(void);
void aap_le_set_key(const unsigned char *key16);
void aap_le_on_adv(unsigned dev, unsigned type, const volatile unsigned char *rpt);

#endif
