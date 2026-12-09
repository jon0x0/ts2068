from pathlib import Path
p=Path('host/flight.asm');s=p.read_text().replace('module_loaded:\n    ;', 'module_loaded:\n    call joystick_init\n    ;').replace('no_boost:\n    ; Optional', 'no_boost:\n    call joystick_controls\n    ; Optional');point=s.index('missing:\n');s=s[:point]+'''joystick_init:
    ld a,7
    out (0f5h),a
    ld bc,000f6h
    in a,(c)
    ld (saved_mixer),a
    res 6,a
    out (0f6h),a
    ld a,1
    ld (joystick_active),a
    ret
joystick_controls:
    ld a,14
    out (0f5h),a
    ld a,(joy_select)
    and 3
    ld b,a
    ld c,0f6h
    in a,(c)
    cpl
    ld d,a
    bit 0,d
    jr z,joy_no_forward
    set 3,e
joy_no_forward:
    bit 1,d
    jr z,joy_no_back
    set 2,e
joy_no_back:
    bit 2,d
    jr z,joy_no_left
    set 0,e
joy_no_left:
    bit 3,d
    jr z,joy_no_right
    set 1,e
joy_no_right:
    bit 7,d
    ret z
    set 4,e
    ret
joystick_restore:
    ld a,(joystick_active)
    or a
    ret z
    ld a,7
    out (0f5h),a
    ld a,(saved_mixer)
    out (0f6h),a
    xor a
    ld (joystick_active),a
    ret
''' +s[point:];s=s.replace('restore:\n    ld bc,','restore:\n    call joystick_restore\n    ld bc,',1);s=s.replace('saved_sp: dw 0','joy_select: db 3\nsaved_mixer: db 0\njoystick_active: db 0\nsaved_sp: dw 0');p.write_text(s)
p=Path('emulator/index.html');s=p.read_text().replace(' · Stop releases controls.', ' · USB gamepad: stick/d-pad flies, button throttles · Stop releases controls.');s=s.replace('async function requestFrame(start,epoch){','''function gamepadKeys(){
 if(typeof navigator==='undefined'||typeof navigator.getGamepads!=='function')return 0;
 const pad=Array.from(navigator.getGamepads()).find(p=>p&&p.connected);if(!pad)return 0;
 const down=i=>!!pad.buttons?.[i]?.pressed;let result=0;
 const x=pad.axes?.[0]||0,y=pad.axes?.[1]||0;
 if(x<-.45||down(14))result|=1;if(x>.45||down(15))result|=2;
 if(y<-.45||down(12))result|=8;if(y>.45||down(13))result|=4;
 if([0,1,2,3,4,5,6,7].some(down))result|=16;return result;
}
async function requestFrame(start,epoch){''').replace('JSON.stringify({keys,dt:', 'JSON.stringify({keys:keys|gamepadKeys(),dt:');p.write_text(s)
p=Path('tools/build_algorithm.sh');s=p.read_text().replace('python3 tools/algorithm.py pack "$output_prefix.mbp" --target megabank', 'python3 tools/algorithm.py wrap "$output_prefix.mbp" --target megabank --output "$output_prefix.amb"\npython3 tools/algorithm.py wrap "$output_prefix.mbp" --target picocart --output "$output_prefix.apc"\npython3 tools/algorithm.py pack "$output_prefix.amb" --target megabank').replace('pack "$output_prefix.mbp" --target picocart', 'pack "$output_prefix.apc" --target picocart');p.write_text(s)
