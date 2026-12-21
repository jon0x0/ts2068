"""Generate the bounded single-core/display adaptation; preserve upstream files."""
from pathlib import Path
import re
ROOT=Path(__file__).resolve().parents[1]
SOURCE=ROOT/'third_party/rp2040-doom/src'
OUT=ROOT/'build/doom/generated'

def replace_once(text,old,new):
    if text.count(old)!=1:
        raise ValueError('Upstream adaptation anchor changed: '+old[:80])
    return text.replace(old,new,1)

def write_generated(path,text):
    if path.name=='cart.S' or not path.exists() or path.read_text()!=text:
        path.write_text(text)

def main():
    OUT.mkdir(parents=True,exist_ok=True)
    symbols=(ROOT/'build/doom/doom-client.sym').read_text()
    addresses={name:int(re.search(r'(?m)^'+name+r'\s+EQU\s+0?([0-9A-F]+)H',symbols)[1],16)
               for name in ['push_saved_sp','push_return']}
    write_generated(OUT/'client_addresses.h',''.join('#define DOOM_'+name.upper()+' 0x%xu\n'%value for name,value in addresses.items()))
    render=(SOURCE/'pd_render.cpp').read_text()
    render=replace_once(render,'#define USE_CORE1_FOR_FLATS 1','#define USE_CORE1_FOR_FLATS 0')
    render=replace_once(render,'#define USE_CORE1_FOR_REGULAR 1','#define USE_CORE1_FOR_REGULAR 0')
    render=replace_once(render,'    sem_release(&core1_wake);','    /* PicoCart owns core 1. */')
    render=replace_once(render,'    sem_release(&core0_done);\n    sem_acquire_blocking(&core1_done);','    /* All rendering has completed on core 0. */')
    # Only the end-frame release is followed by this debug marker.
    render=replace_once(render,'    sem_release(&render_frame_ready);\n    DEBUG_PINS_CLR(start_end, 2);',
                        '    sem_release(&render_frame_ready);\n    doom_capture_frame();\n    DEBUG_PINS_CLR(start_end, 2);')
    render='#include "bridge.h"\nextern "C" void doom_capture_frame(void);\n'+render
    write_generated(OUT/'pd_render.cpp',render)
    video=(SOURCE/'pico/i_video.c').read_text()
    start=video.index('void I_InitGraphics(void)')
    end=video.index('\n}\n',start)+3
    video=video[:start]+'''void I_InitGraphics(void) {
    stbar = resolve_vpatch_handle(VPATCH_STBAR);
    sem_init(&render_frame_ready, 0, 2);
    sem_init(&display_frame_freed, 1, 2);
    pd_init();
    initialized = true;
}
'''+video[end:]
    a=video.index('            scanline_funcs[display_video_type](buffer->data+1, scanline);')
    b=video.index('            uint16_t *p = (uint16_t *) buffer->data;',a)
    body=video[a:b].replace('buffer->data+1','out').replace('(buffer->data + 1)','out')
    video+='''
/* Scanline composition (including overlays) is upstream's implementation,
 * consumed synchronously, without a PIO, IRQ or second rendering core. */
void doom_capture_frame(void) {
    static uint32_t line[SCREENWIDTH/2];
#if USE_INTERP
    need_save = true;
    interp_updated = 0;
#endif
    new_frame_stuff();
    for (int scanline=0;scanline<SCREENHEIGHT;scanline++) {
        uint32_t *out=line;
        if (display_video_type!=VIDEO_TYPE_TEXT) {
'''+body+'''
        } else {
            memset(line,0,sizeof(line));
        }
        doom_video_row((unsigned)scanline,(const uint16_t *)line);
    }
#if USE_INTERP
    if (interp_updated) {
        interp_restore_static(interp0, &interp0_save);
        interp_restore_static(interp1, &interp1_save);
    }
#endif
    doom_video_present();
}
'''
    video='#include "bridge.h"\n'+video
    write_generated(OUT/'i_video.c',video)
    loop=(SOURCE/'d_loop.c').read_text()
    old='''            if (net_client_connected && lplayer_count < 2) {
                net_client_connected = false;
                piconet_stop();
            }'''
    loop=replace_once(loop,old,'#if USE_PICO_NET\n'+old+'\n#endif')
    write_generated(OUT/'d_loop.c',loop)
    system=(SOURCE/'pico/i_system.c').read_text()
    start=system.index('void __attribute((noreturn)) I_Quit (void)')
    end=system.index('\n}\n',start)+3
    system=system[:start]+'''void __attribute((noreturn)) I_Quit(void) {
    watchdog_reboot(0,0,0);
    for(;;)tight_loop_contents();
}
'''+system[end:]
    write_generated(OUT/'i_system.c',system)
    menu=(SOURCE/'doom/m_menu.c').read_text()
    block='''    // "Game" for Network
    V_DrawPatchDirect(OptionsDef.x + 105, OptionsDef.y + LINEHEIGHT * networkgame,
                      VPATCH_HANDLE(VPATCH_NAME(M_GAME)));'''
    menu=replace_once(menu,block,'#if NET_MENU\n'+block+'\n#endif')
    write_generated(OUT/'m_menu.c',menu)
    game=(SOURCE/'doom/g_game.c').read_text()
    game=replace_once(game,'#if PICO_ON_DEVICE\nstatic boolean save_game_clear',
                      '#if PICO_ON_DEVICE && !NO_USE_SAVE\nstatic boolean save_game_clear')
    game=replace_once(game,'void G_BuildTiccmd (ticcmd_t* cmd, int maketic) \n{ ',
                      'void G_BuildTiccmd (ticcmd_t* cmd, int maketic) \n{ \n    doom_input_commit();')
    game='#include "bridge.h"\n'+game
    write_generated(OUT/'g_game.c',game)
    cart=str(ROOT/'build/doom/doom-cart.bin').replace('\\','/')
    write_generated(OUT/'cart.S','.section .rodata.doom_cart,"a",%progbits\n.balign 4\n.global doom_cart_start,doom_cart_end\ndoom_cart_start:\n.incbin "'+cart+'"\ndoom_cart_end:\n')

if __name__=='__main__':main()
