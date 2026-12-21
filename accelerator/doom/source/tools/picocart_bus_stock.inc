static void __attribute__((noinline,noclone)) __not_in_flash_func(bus_core_150)(void) {
    save_and_disable_interrupts();
    // RAM policy can enable the upload window after the client handshake.
    uint32_t reads = 0, writes = 0;
#ifdef CP_VIDEO_STREAM
    unsigned video_bus_select=0;
#endif
    for (;;) {
        uint32_t g = sio_hw->gpio_in;
#ifdef CP_VIDEO_STREAM
        // The cart has no hardware /BE gating. Explicit markers are issued
        // from HOME code before any SRAM access and after its final access.
        if (!(g & ((1u<<28)|M_WR)) && (g&M_MREQ)) {
            // I/O data is behind the disabled buffer. Immediate OUT (n),A
            // echoes A in the high address byte; decode that, never MD.
            unsigned port=g&255,value=(g>>8)&255;
            while(!(sio_hw->gpio_in&((1u<<28)|M_WR))){}
            if(port==0xfd)video_bus_select=value;
            else if(port==0xfc&&video_bus_select==0x1f)video_bus_marker(value);
            continue;
        }
#endif
#ifdef CP_VIDEO_STREAM
        if(video_bus_parked)continue;
#endif
        if (!(g & (M_ROSCS | M_MREQ | M_RD))) {                       // dock read
            uint32_t a = g & 0xffff;
            sio_hw->gpio_clr = M_MD;
            sio_hw->gpio_set = (uint32_t)((volatile uint8_t *)image)[a] << PIN_MD0;
            sio_hw->gpio_oe_set = M_MD;
            while (!(sio_hw->gpio_in & (M_RD | M_ROSCS))) { }
            sio_hw->gpio_oe_clr = M_MD;
            n_reads = ++reads; last_addr = a;
        } else if (!(g & (M_ROSCS | M_MREQ | M_WR))) {                // dock write
            uint32_t a = g & 0xffff;
            for (volatile int i = 0; i < 4; i++) { }                // let the buffer settle
            uint8_t d = (sio_hw->gpio_in >> PIN_MD0) & 0xff;
            if (ram_chunks & (1u << (a >> 13))) ((volatile uint8_t *)image)[a] = d;
            if (a == MAILBOX) mailbox = 0x100u | d;
            while (!(sio_hw->gpio_in & (M_WR | M_ROSCS))) { }
            n_writes = ++writes; last_addr = a;
        }
    }
}

