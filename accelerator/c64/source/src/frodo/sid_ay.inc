/* Experimental SID-guided square-wave synthesis. Like speech2ay, the AY
 * oscillators run autonomously; known SID pitches and live envelopes replace
 * offline PCM pitch/search fitting. One SID voice per AY channel. Shared
 * noise follows the strongest noise voice. Filters/sync/ring/digis omitted. */
void MOS6581::AYFrame(uint8_t out[14]) const {
    static const uint16_t levels[16]={0,836,1212,1773,2619,3875,5397,8823,10392,16706,23339,29292,36969,46421,55195,65535};
    /* This platform fixes SIDType to DIGITAL_6581 and calls only after boot. */
    uint8_t env[3];
    static_cast<const DigitalRenderer*>(the_renderer)->Levels(env);
    memset(out,0,14);out[7]=63;out[13]=255;
    unsigned loudest=0;
    for(unsigned i=0;i<3;i++){
        const uint8_t *v=regs+7*i;
        unsigned f=v[0]|unsigned(v[1])<<8,ctrl=v[4],wave=ctrl>>4;
        unsigned period=f?(1878181u+f/2)/f:4095;
        if(period>4095)period=4095; /* 16-bit SID pitch implies period >= 28. */
        out[2*i]=period;out[2*i+1]=period>>8;
        unsigned amplitude=unsigned(env[i])*(regs[24]&15)*17;
        if(!f||!wave||(ctrl&8)||(i==2&&(regs[24]&128)&&!(regs[23]&4)))amplitude=0;
        if(wave&4){
            unsigned duty=(v[2]|unsigned(v[3]&15)<<8);
            amplitude=(amplitude*((duty*(4096-duty))>>8))>>14;
        }else if(wave&2)amplitude=amplitude*2/3;
        else if(wave&1)amplitude=amplitude*4/5;
        unsigned volume=0;
        for(unsigned j=1;j<16;j++)if(amplitude>=(unsigned(levels[j-1])+levels[j])/2)volume=j;
        out[8+i]=volume;
        if(volume){
            if(wave&7)out[7]&=~(1u<<i);
            if(wave&8){
                out[7]&=~(8u<<i);
                if(amplitude>loudest){loudest=amplitude;unsigned noise=period>>4;out[6]=noise>31?31:noise?noise:1;}
            }
        }
    }
}
