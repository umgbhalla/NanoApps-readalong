#include <assert.h>
#include <stdio.h>
#include "hb_sdk.h"
#include "hb_landscape.h"

static int32_t x, y;
static uint32_t now;
void hb_accel_read_raw(int32_t out[3]) { out[0]=x; out[1]=y; out[2]=0; }
uint32_t hb_time_uptime_us(void) { return now; }
int32_t hb_settings_get_int(const char *k, int32_t d) { (void)k; return d; }
void hb_settings_set_int(const char *k, int32_t v) { (void)k; (void)v; }
static unsigned int pixels[240*432], physical[240*432];

int main(void)
{
    now = UINT32_MAX - 100000;
    x = -65536;
    assert(!hb_orientation());
    now += 100000;
    assert(!hb_orientation());
    now += 100000;
    assert(hb_orientation()==90 && hb_orientation_changed() && !hb_orientation_changed());
    x = INT32_MIN; y = INT32_MIN;
    assert(hb_orientation()==90);
    x = 0; y = -65000;
    now += 500000;
    assert(hb_orientation()==90);
    for (int i=0;i<2;i++) { now+=100000; hb_orientation(); }
    assert(hb_orientation()==0 && hb_orientation_changed());
    x=-43000; y=40000;
    for (int i=0;i<5;i++) { now+=100000; assert(!hb_orientation()); }
    for (int i=0;i<240*432;i++) pixels[i] = i;
    hb_landscape_copy(physical,pixels,0,0,431,239,0);
    for (int i=0;i<240*432;i++)
        assert(physical[i] == (0xff000000u | ((239-i%240)*432+i/240)));
    pixels[431] = 0x123456;
    hb_landscape_copy(physical,pixels,431,0,431,0,0);
    assert(physical[240*432-1] == 0xff123456);
    x = 65536; y = 0;
    for (int i=0;i<3;i++) { now+=100000; hb_orientation(); }
    assert(hb_orientation()==270 && hb_orientation_changed());
    pixels[431] = 431;
    hb_landscape_copy(physical,pixels,0,0,431,239,1);
    for (int i=0;i<240*432;i++)
        assert(physical[i] == (0xff000000u | (i%240*432 + 431-i/240)));
    pixels[431] = 0x123456;
    hb_landscape_copy(physical,pixels,431,0,431,0,1);
    assert(physical[0] == 0xff123456 && physical[1] == (0xff000000u | 863));
    puts("PASS debounce, timer wrap, invalid, diagonal, full transpose and dirty corner");
}
