"""Compile the actual firmware gate functions with a GPIO/lock test harness."""
import re,subprocess
from pathlib import Path
root=Path(__file__).resolve().parents[1]
src=(root/'build/video-runtime/firmware/romemu/main.c').read_text()
part=src[src.index('static critical_section_t video_bus_lock;'):src.index('#else\n#define video_bus_enable')]
harness='''#include <assert.h>
#include <stdbool.h>
#include <stdio.h>
typedef int critical_section_t;
#define PIN_BUS_OFF 32
#define __not_in_flash_func(x) x
static bool locked,off;
static void critical_section_enter_blocking(int *p){(void)p;assert(!locked);locked=true;}
static void critical_section_exit(int *p){(void)p;assert(locked);locked=false;}
static void gpio_put(int p,bool v){assert(p==32&&locked);off=v;}
'''+part+'''
int main(void){
 video_bus_enable(false);assert(off);
 video_bus_enable(true);assert(!off);
 video_bus_marker(0xa5);assert(off);
 video_bus_enable(true);assert(off);
 video_bus_marker(12);assert(off);
 video_bus_enable(false);video_bus_marker(0);assert(off);
 video_bus_enable(true);assert(!off);
 video_bus_marker(0xa5);assert(off);video_bus_marker(0);assert(!off);
 assert(!locked);puts("Physical bus gate: park/resume, invalid marker and power-off precedence: PASS");
}
'''
out=root/'build/video-bus-gate-test.c';out.write_text(harness)
subprocess.run(['gcc','-std=c11','-Wall','-Wextra',str(out),'-o',str(root/'build/video-bus-gate-test.exe')],check=True)
subprocess.run([str(root/'build/video-bus-gate-test.exe')],check=True)
src+='\n'+ '\n'.join((root/'build/video-runtime/firmware/romemu'/name).read_text() for name in ['picocart_bus_stock.inc','picocart_bus_strobed.inc'])
assert 'if(video_bus_parked)continue;' in src
assert 'value=(g>>8)&255;' in src, 'I/O data is inaccessible behind the disabled buffer; decode immediate OUT address echo'
assert 'value=(sio_hw->gpio_in>>PIN_MD0)&255;' not in src
