/* Force-included (-include) into sdk/audio/hba_engine.c and sdk/audio/hba_output.c for
 * the host test: routes the firmware access points to the simulated SFX
 * voice engine / stdio reader in test_audio_host.c and charges simulated
 * decode time. Not used by the device build. */
#ifndef HBA_HOST_HOOKS_H
#define HBA_HOST_HOOKS_H
#include <stdint.h>

void     host_sfx_ctor(void *d);
void     host_sfx_dtor(void *d);
void    *host_sfx_inst(void);
void     host_sfx_play(void *player, void *desc);
uint32_t host_ptr32(const void *p);
uint32_t host_voice_rd32(uint32_t v, uint32_t off);
void     host_busy_wait(void);

#define HBA_SFX_CTOR(d)           host_sfx_ctor(d)
#define HBA_SFX_DTOR(d)           host_sfx_dtor(d)
#define HBA_SFX_PLAYER_INST()     host_sfx_inst()
#define HBA_SFX_PLAY(p, d)        host_sfx_play((p), (d))
#define HBA_PTR32(p)              host_ptr32(p)
#define HBA_VOICE_RD32(v, off)    host_voice_rd32((v), (off))
#define HBA_BUSY_WAIT_HOOK()      host_busy_wait()

void host_fobj_open(void *o, const char *path, int a2, int a3, uint32_t a4, uint32_t a5, void *a6);
void host_fobj_close(void *o);
int  host_fobj_ready(void *o);
int  host_fobj_read(void *o, uint32_t n, void *buf, uint32_t *got);
#define HBA_FOBJ_OPEN  host_fobj_open
#define HBA_FOBJ_CLOSE host_fobj_close
#define HBA_FOBJ_READY host_fobj_ready
#define HBA_FOBJ_READ  host_fobj_read

/* hba_engine.c's decode calls go through a wrapper that charges device time. */
#define mp3dec_decode_frame host_mp3dec_decode_frame
#endif
