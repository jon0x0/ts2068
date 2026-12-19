// Overclock server: data capture follows the external strobe, not a CPU-delay
// loop. This improves sampling margins; real hardware still needs qualification.
static void __attribute__((noinline,noclone)) __not_in_flash_func(bus_core_clocked)(void) {
    save_and_disable_interrupts();
    uint32_t reads=0,writes=0;
#ifdef CP_VIDEO_STREAM
    unsigned video_bus_select=0;
#endif
    for (;;) {
        uint32_t g=sio_hw->gpio_in;
#ifdef CP_VIDEO_STREAM
        if (!(g&((1u<<28)|M_WR))&&(g&M_MREQ)) {
            unsigned port=g&255,value=(g>>8)&255;
            while(!(sio_hw->gpio_in&((1u<<28)|M_WR))){}
            if(port==0xfd)video_bus_select=value;
            else if(port==0xfc&&video_bus_select==0x1f)video_bus_marker(value);
            continue;
        }
        if(video_bus_parked)continue;
#endif
        if (!(g&(M_ROSCS|M_MREQ|M_RD))) {
            // Recheck the request/address together. Never enable data output
            // based solely on an older control snapshot.
            g=sio_hw->gpio_in;
            if(g&(M_ROSCS|M_MREQ|M_RD))continue;
            uint32_t a=g&0xffff;
            sio_hw->gpio_clr=M_MD;
            sio_hw->gpio_set=(uint32_t)((volatile uint8_t *)image)[a]<<PIN_MD0;
            if(sio_hw->gpio_in&(M_ROSCS|M_MREQ|M_RD))continue;
            sio_hw->gpio_oe_set=M_MD;
            while(!(sio_hw->gpio_in&(M_ROSCS|M_MREQ|M_RD))){}
            // No extra hold delay: RD also changes the external buffer's
            // direction, so release the MCU data pins promptly.
            sio_hw->gpio_oe_clr=M_MD;
            n_reads=++reads;last_addr=a;
        } else if (!(g&(M_ROSCS|M_MREQ|M_WR))) {
            g=sio_hw->gpio_in;
            if(g&(M_ROSCS|M_MREQ|M_WR))continue;
            uint32_t a=g&0xffff;
            uint8_t d;
            do {
                // Ignore the final (inactive) sample: the external buffer
                // may already be disabled when the strobe goes inactive.
                d=(g>>PIN_MD0)&0xff;
                g=sio_hw->gpio_in;
            } while(!(g&(M_ROSCS|M_MREQ|M_WR)));
            if(ram_chunks&(1u<<(a>>13)))((volatile uint8_t *)image)[a]=d;
            if(a==MAILBOX)mailbox=0x100u|d;
            n_writes=++writes;last_addr=a;
        }
    }
}
