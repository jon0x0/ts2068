from pathlib import Path
p=Path('tools/generate_picocart_client.py');s=p.read_text();i=s.index("Path('host/picocart_client.asm').write_text(s)")
insert='''# Negotiate compiled PUSH streams only with firmware advertising them.
s=s.replace('    call private_irq_init\\n    call joystick_init',"""    call private_irq_init
    call joystick_init
    ld a,(0b107h)
    and 4
    jr z,display_configured
    ld hl,compiled_sp
    ld (0b116h),hl
    ld a,11
    call command
    call wait_idle
    jp c,failed
display_configured:""",1)
s=s.replace('copy_frame:\\n',"""copy_frame:
    ld a,(0b107h)
    and 4
    jr z,copy_memory
    ld (compiled_sp),sp
    ld a,033h
    out (0f4h),a
    jp 0
compiled_sp: dw 0
copy_memory:
""",1)
# Queue next render before drawing the published immutable stream.
a=s.index('    call controls\\n',s.index('frame_loop:'))
b=s.index('    ld a,3\\n    call command\\n    call wait_ready',a)
inputs=s[a:b]
end=s.index('    jp frame_loop',b)+len('    jp frame_loop')
s=s[:a]+"""    ld a,(0b107h)
    and 2
    jr z,serial_render
    call wait_ready
    jp c,failed
    ld a,10
    call command
    jr wait_next_frame
serial_render:
    call prepare_inputs
    ld a,3
    call command
wait_next_frame:
    call wait_ready
    jp c,failed
    jp frame_loop
prepare_inputs:
"""+inputs+"""    ret
"""+s[end:]
s=s.replace('frame_loop:\\n',"""frame_loop:
    ld a,(0b107h)
    and 2
    jr z,copy_now
    call prepare_inputs
    ld a,9
    call command
copy_now:
""",1)
'''
s=s[:i]+insert+s[i:];p.write_text(s)
p=Path('firmware/accelerator_format.h');s=p.read_text().replace('#define ACC_TERRAIN_MESH 32u','#define ACC_TERRAIN_MESH 32u\n#define ACC_COMPILED_PUSH 64u').replace('ACC_DOCK_RAM|ACC_TERRAIN_MESH)','ACC_DOCK_RAM|ACC_TERRAIN_MESH|ACC_COMPILED_PUSH)');p.write_text(s)
p=Path('tools/algorithm.py');s=p.read_text().replace("'.apc',39)","'.apc',103)").replace('data[6] not in (1,2,3)','data[6] not in (1,2,3,4)');p.write_text(s)
p=Path('firmware/coprocessor.c');s=p.read_text().replace('data[6]<=3','data[6]<=4');p.write_text(s)
p=Path('firmware/terrain_mesh.inc');s=p.read_text().replace('static void mesh_render(uint8_t *rgb,uint16_t *depth){','static void mesh_render(uint8_t *rgb,uint16_t *depth,unsigned fast){\n unsigned columns=fast?33:65;');s=s.replace('col<65','col<columns').replace('(float)col/32','(float)col/((columns-1)*.5f)').replace('col<64','col+1<columns').replace('forward+3+fmaxf(0,forward)*.04f','forward+(fast?4:3)+fmaxf(0,forward)*(fast?.06f:.04f)');p.write_text(s)
p=Path('firmware/terrain.c');s=p.read_text().replace('if(quality==3){','if(quality>=3){').replace('mesh_render(rgb,workspace.depth);','mesh_render(rgb,workspace.depth,quality==4);').replace('edge_us=quality==3?0:','edge_us=quality>=3?0:');p.write_text(s)
p=Path('emulator/runtime.c');s=p.read_text().replace('q=q==3?3:q==2?2:1;','q=q>=1&&q<=4?q:1;');p.write_text(s)
