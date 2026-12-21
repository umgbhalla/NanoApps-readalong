/*
 * hb_shared.h — state the resident shares with the running app.
 *
 * There is no safe fixed DRAM on the untethered Nano 7: 0x0910xxxx-0x094xxxxx
 * is all live OS heap. So the resident owns one hb_shared_t inside its own
 * heap-loaded image and hands its address to every app entry (the 5th
 * payload_entry argument). The SDK reaches it through the global `hb_shared`,
 * which each image sets at entry; it is NULL until then (every user checks).
 *
 * Bump HB_SHARED_VERSION when the layout changes. Surface runtimes require an
 * exact version match, so a field that old apps can safely ignore is appended
 * with its own magic instead (touch_snap below) and the version stays put.
 */
#ifndef HB_SHARED_H
#define HB_SHARED_H

#include <stdint.h>
#include "hb_net.h"
#include "hb_statusicon.h"
#include "hb_bt.h"

#define HB_SHARED_MAGIC    0x48534248u   /* 'HBSH' */
#define HB_SHARED_VERSION  2u

/* Every OS finger queue's newest sample, copied by the resident at each touch
 * event before the OS drains the queues (polling from an app frame races that
 * drain). finger[q] = { id, status, x, y }; status HB_TOUCH_SNAP_EMPTY when the
 * queue held nothing readable. seq is bumped after each copy. Check magic first:
 * residents before this field existed leave whatever follows hb_shared there. */
#define HB_TOUCH_SNAP_MAGIC  0x504e5354u   /* 'TSNP' */
#define HB_TOUCH_SNAP_EMPTY  0xff
typedef struct {
    uint32_t magic;                       /* HB_TOUCH_SNAP_MAGIC                 */
    volatile uint32_t seq;
    volatile int32_t finger[8][4];        /* id, status, x, y                    */
} hb_touch_snap_t;

/* Pre-desktop cohesive Auto-Boot handoff (used by silver_resident -> iOS app
 * when /iOS/.autoboot is armed and no bypass key is held). Appended with its
 * own magic so HB_SHARED_VERSION stays 2 and existing apps remain ABI-compatible. */
#define HB_PREBOOT_MAGIC     0x4f545541u   /* 'AUTO' */
typedef struct {
    volatile uint32_t magic;               /* HB_PREBOOT_MAGIC when active       */
    volatile int32_t  devcolor;            /* device color index (0..11)         */
    volatile uint32_t keep_logo;           /* 1 = preserve RetailOS boot logo    */
    volatile uint32_t reserved;
} hb_preboot_t;


/* ---- ReadAlong media-key mailbox (appended, version unchanged) ------------
 * The resident's global HandlePlayPause hook consumes the physical Play/Pause
 * action while the foreground app has set claim=1, and bumps seq/action for the
 * app to service in its frame callback. Older residents end before this field;
 * check magic == HB_RA_MEDIA_MAGIC before touching it. */
#define HB_RA_MEDIA_MAGIC 0x52414D44u   /* 'DMAR' */
typedef struct {
    volatile uint32_t magic;
    volatile uint32_t seq;
    volatile uint32_t action;   /* 1 = toggle play/pause */
    volatile uint32_t claim;    /* 1 while ReadAlong owns the physical key */
} hb_ra_media_t;

#define HB_PLATFORM 0x5031u
#define HB_SERVICE_AUDIO 1u
#define HB_SERVICE_HUD_TEST 2u
#define HB_SERVICE_DIRECTORY 4u
#define HB_SERVICE_AUDIO_POWER 8u
#define HB_SERVICE_HOME 16u
#define HB_SERVICE_LAUNCH 32u
#define HB_SERVICE_BOOK 64u
struct hb_bg_message;
#define HB_KEYS_V2 0x52414b32u
#define HB_KEYS_COUNT 16u
typedef struct { uint32_t seq, code, time_us; } hb_key_event_t;

typedef struct hb_shared {
    uint32_t magic;                       /* HB_SHARED_MAGIC                     */
    uint32_t version;                     /* HB_SHARED_VERSION                   */
    /* Resident-latched touch mailbox [magic, x, y, pressed] (see hb_touch_mb.h). */
    volatile int32_t touch[4];
    /* One app-owned hb_os_alloc block the resident frees on unload (hb_heap.h). */
    void *volatile aux_block;
    /* Screenshot app toggles: 0 off / 1 screenshot / 2 record on triple-click
     * Home; demo status bar (9:41, full battery). */
    volatile uint8_t screenshot_mode;
    volatile uint8_t statusbar_demo;
    uint16_t platform;  /* former zero padding, HB_PLATFORM for appended services */
    /* The resident's trace ring logger (hb_trace_log forwards here). */
    void (*trace)(const char *tag, uint32_t v1, uint32_t v2);
    /* Stop asynchronous work; return zero while the OS still owns app memory.
     * The resident must not unload or reinitialize the image until this returns 1. */
    int (*prepare_unload)(void);
    /* Appended (version unchanged): multi-finger snapshot, see hb_touch_snap_t. */
    hb_touch_snap_t touch_snap;
    /* Appended (version unchanged): pre-desktop cohesive Auto-Boot handoff. */
    hb_preboot_t preboot;
    /* Appended (version unchanged): status-bar icons, see hb_statusicon.h. Check
     * statusicon.magic == HB_STATUSICON_SLOT_MAGIC first: older residents end before it. */
    hb_statusicon_slot_t statusicon;
    /* Appended (version unchanged): Bluetooth serial link, see hb_bt.h. Check
     * bt.magic == HB_BT_SLOT_MAGIC first: older residents end before it. */
    hb_bt_slot_t bt;
    /* Appended (version unchanged): networking over Bluetooth tethering, see hb_net.h.
     * Check net.magic == HB_NET_SLOT_MAGIC first: older residents end before it. */
    hb_net_slot_t net;
    /* Appended, self-identifying extension; old apps ignore it. The AAP app
     * must validate magic, ABI and size before accessing resident-owned state. */
    uint32_t aap_magic;
    void *aap_state;
    /* Appended (version unchanged): ReadAlong media-key mailbox. */
    hb_ra_media_t ra_media;
    /* Preserve ReadAlong v2 offsets. Check platform before using the tail. */
    uint32_t key_version, key_capacity;
    hb_key_event_t events[HB_KEYS_COUNT];
    uint8_t key_armed, services;
    uint16_t reserved;
    uint32_t foreground, key_owner;
    void (*on_exit)(void);
    int (*background)(struct hb_bg_message *);
    uint32_t hud_owner;
    int (*service)(uint32_t id, void *message, uint32_t bytes);
    /* Only when HB_SERVICE_AUDIO_POWER is advertised. */
    uint32_t surface_audio_us, daemon_audio_us;
    uint32_t home_request; /* foreground app ID, only with HB_SERVICE_HOME */
    uint32_t speech_audio_us; /* only with HB_SERVICE_BOOK */
} hb_shared_t;

/* Set by the image's entry (resident: its own block; app: the entry argument). */
extern hb_shared_t *hb_shared;

/* Surface-app entry: the resident calls entry(0, fb, w, h, shared). */
typedef void *(*hb_surface_entry_t)(int op, void *fb, int w, int h, hb_shared_t *sh);

#endif /* HB_SHARED_H */
