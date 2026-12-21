/* Disposable guest only. Observe the existing player. No stock commands,
 * listener registration, object construction or writes through OS pointers. */
static void observe_music(unsigned phase, const hb_audio_state_t *a)
{
    uintptr_t p = *(volatile uint32_t *)0x088132f8u;
    if ((p & 3u) || p < 0x08000000u || p > 0x0bfffd38u ||
        *(volatile uint32_t *)p != 0x087a1af0u ||
        *(volatile uint32_t *)0x087a1cd8u != 0x081f71dbu ||
        *(volatile uint32_t *)0x087a1cf0u != 0x081f8fe9u) {
        hb_trace_log("NPBAD", phase, p);
        return;
    }
    /* The raw transport state and dependent object are independent of
     * SDK command intent. hb_media_state() collapses paused and stopped. */
    unsigned state = *(volatile uint8_t *)(p + 0x79u);
    hb_trace_log("NPSTOCK", p, *(volatile uint32_t *)(p + 0x70u));
    hb_trace_log("NPSTATE", phase, state);
    hb_trace_log("NPVOICE", a->pos_ms, a->playing);
}
