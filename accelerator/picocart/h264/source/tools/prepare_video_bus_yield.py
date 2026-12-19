"""Add opt-in I/O park/resume to the experimental PicoCart video firmware.

Register 1Fh is unassigned by Megabank. FDh=1Fh, FCh=A5h parks PicoCart's
physical bus buffer; FCh=00h resumes it. Old clients never emit the marker.
"""
from pathlib import Path
def prepare(root):
 p=root/'firmware/romemu/main.c';s=p.read_text()
 if 'video_bus_marker' not in s:
  s=s.replace('#include "pico/multicore.h"','#include "pico/multicore.h"\n#include "pico/critical_section.h"')
  at='static void __not_in_flash_func(bus_core)(void) {'
  code='''#ifdef CP_VIDEO_STREAM
static critical_section_t video_bus_lock;
static bool video_bus_allowed,video_bus_parked;
static void __not_in_flash_func(video_bus_enable)(bool enabled){
 critical_section_enter_blocking(&video_bus_lock);
 video_bus_allowed=enabled;
 gpio_put(PIN_BUS_OFF,!enabled||video_bus_parked);
 critical_section_exit(&video_bus_lock);
}
static void __not_in_flash_func(video_bus_marker)(unsigned value){
 if(value!=0xa5&&value!=0)return;
 critical_section_enter_blocking(&video_bus_lock);
 video_bus_parked=value==0xa5;
 gpio_put(PIN_BUS_OFF,!video_bus_allowed||video_bus_parked);
 critical_section_exit(&video_bus_lock);
}
#else
#define video_bus_enable(enabled) gpio_put(PIN_BUS_OFF,!(enabled))
#endif
'''
  s=s.replace(at,code+'\n'+at)
  s=s.replace('uint32_t reads = 0, writes = 0;','uint32_t reads = 0, writes = 0;\n#ifdef CP_VIDEO_STREAM\n    unsigned video_bus_select=0;\n#endif',1)
  before='''        if (!(g & (M_ROSCS | M_MREQ | M_RD))) {'''
  after='''#ifdef CP_VIDEO_STREAM
        // The cart has no hardware /BE gating. Explicit markers are issued
        // from HOME code before any SRAM access and after its final access.
        if (!(g & ((1u<<28)|M_WR)) && (g&M_MREQ)) {
            // The buffer is disabled during I/O (/MREQ high), so MD does
            // not carry the CPU's I/O data. OUT (n),A echoes A on A15..A8.
            // Our marker uses only these immediate OUT instructions.
            unsigned port=g&255,value=(g>>8)&255;
            while(!(sio_hw->gpio_in&((1u<<28)|M_WR))){}
            if(port==0xfd)video_bus_select=value;
            else if(port==0xfc&&video_bus_select==0x1f)video_bus_marker(value);
            continue;
        }
#endif
        if (!(g & (M_ROSCS | M_MREQ | M_RD))) {'''
  assert before in s;s=s.replace(before,after,1)
  # All runtime power/menu/detach decisions use the same gate lock. Keep the
  # initial GPIO-safe write before any other initialization exactly as-is.
  s=s.replace('gpio_put(PIN_BUS_OFF, 1);','video_bus_enable(false);')
  s=s.replace('gpio_put(PIN_BUS_OFF, !want_bus);','video_bus_enable(want_bus);')
  s=s.replace('gpio_put(PIN_BUS_OFF,1);','video_bus_enable(false);')
  s=s.replace('int main(void) {','int main(void) {\n#ifdef CP_VIDEO_STREAM\n    critical_section_init(&video_bus_lock);\n#endif',1)
  # Installing a new cartridge starts unparked; the old core is stopped and
  # core 0 has already disabled the physical buffer before install().
  s=s.replace('memcpy(image, img->data, sizeof image);','''#ifdef CP_VIDEO_STREAM
    video_bus_parked=false;
#endif
    memcpy(image, img->data, sizeof image);''',1)
  p.write_text(s)
 s=p.read_text()
 s=s.replace('            for(volatile int i=0;i<4;i++){}\n            unsigned port=g&255,value=(sio_hw->gpio_in>>PIN_MD0)&255;',
 '''            // I/O data is behind the disabled buffer. Immediate OUT (n),A
            // echoes A in the high address byte; decode that, never MD.
            unsigned port=g&255,value=(g>>8)&255;''')
 if 'if(video_bus_parked)continue;' not in s:
  s=s.replace('        if (!(g & (M_ROSCS | M_MREQ | M_RD))) {','#ifdef CP_VIDEO_STREAM\n        if(video_bus_parked)continue;\n#endif\n        if (!(g & (M_ROSCS | M_MREQ | M_RD))) {',1)
 p.write_text(s)
 p=root/'firmware/romemu/coprocessor_cart.c';s=p.read_text()
 if '"YLD1"' not in s:
  s=s.replace('memcpy((void *)(memory+M+0x2c),"VID1",4);','memcpy((void *)(memory+M+0x2c),"VID1",4);\n memcpy((void *)(memory+M+0x28),"YLD1",4);')
  p.write_text(s)
if __name__=='__main__':prepare(Path(__file__).resolve().parents[1]/'build/video-runtime')
