# Returning to Home

Include hb_home.h. Call the API once on a committed gesture release,
from the foreground app's UI callback. Return normally. A result of 1
means queued. Zero means an older resident, no foreground app or an
already pending request. Keep the physical button available.

```c
#include "hb_home.h"

static void on_exit_gesture(void)
{
    (void)hb_app_request_home();
}
```

RC5.1 appends a capability-gated owner ID to the ABI 2 shared block.
The heartbeat takes the request on the UI task and checks the current
view and foreground app. Hiding the view or tearing it down cancels
pending work. The handler re-arms the timer before calling Silver since
exit can destroy the timer synchronously. Normal exit callbacks still
run. Do not free the surface, close P8, synthesize keys or pop views.

On 39A10023 the global dispatcher at 0x0823e520 compares the action
name at 0x0823e654 with HandleHomeButtonUp. The branch at 0x0823f8f4
ignores the payload except for the support-query sentinel. It calls
0x082406d6 with the global controller. The resident resolves that same
controller at 0x083fb524 and calls the original dispatcher. The stock
path decides whether to navigate and owns the transition.

## Checks

Host test_home.c covers compatibility, duplicate suppression, ownership
and cancellation. r722105 built the five RC5.1 targets and ran the host
suite. Guest r9f6bf9 used the new resident with older audio services.
Guest r592d09 staged all five files from the exact release ZIP and passed. The test-only Narration
surface claims keys, releases a top-strip tap into two immediate requests,
then lets the stock exit hook run. Only the first request is accepted.
One real Home key replay between two requests gives the comparison.

| Observation | Result |
|---|---|
| Exit destination and callbacks | 0x13 every time, one app callback per exit |
| P8 after first request | Paused and resumed at 6417 ms, returned at 8267 ms |
| P8 after physical Home | Returned playing at 13408 ms |
| Key isolation | Three clean claims, no foreground media events, two background singles |
| Home images | All five identical, including the final return after closing audio |

Use the P6 build and guest procedure with HB_HOME_GUEST, home.json and
the release timestamp. Calibrated replay merges overlapping rings and
checks their content. The physical button in this test is emulated.
Hardware checks go through Claude.
