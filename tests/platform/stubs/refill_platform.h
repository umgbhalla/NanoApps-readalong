/* Drive the public API through its foreground fallback on the virtual clock. */
static void sleep_us(uint32_t us) { (void)us; }
static int spawn(void *(*entry)(void *)) { (void)entry; return 0; }
static int returned(void) { return 1; }
