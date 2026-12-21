#include <assert.h>
#include <stdio.h>
#include "home.h"

hb_shared_t *hb_shared;
int main(void)
{
    hb_shared_t s = {0};
    assert(!hb_app_request_home());
    hb_shared = &s;
    s.foreground = 7;
    assert(!hb_app_request_home());
    s.platform = HB_PLATFORM;
    assert(!hb_app_request_home());
    s.services = HB_SERVICE_HOME;
    assert(hb_app_request_home() && !hb_app_request_home());
    assert(!take_home_request(&s,8) && !take_home_request(&s,7));
    assert(hb_app_request_home() && take_home_request(&s,7));
    assert(!take_home_request(&s,7));
    assert(hb_app_request_home());
    cancel_home_request(&s);
    assert(!take_home_request(&s,7));
    s.foreground = 0;
    assert(!hb_app_request_home());
    puts("PASS Home compatibility, duplicate, owner, cancellation and one-shot delivery");
}
