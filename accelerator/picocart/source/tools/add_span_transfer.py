from pathlib import Path
p=Path('firmware/picocart/coprocessor_cart.c');s=p.read_text();s=s.replace('static uint8_t last_request,generation;','static uint8_t last_request,generation;\nstatic bool frame_published;')
s=s.replace('store_seen=false;\n cart_hash=0;','store_seen=false;frame_published=false;\n cart_hash=0;',1)
s=s.replace(' memory[M+5]=generation;', ' memory[M+7]=1; /* feature bit 0: B200 changed-span table */\n memory[M+5]=generation;',1)
s=s.replace('  last_request=0;', '  frame_published=false;last_request=0;',1)
s=s.replace('case 1:pending=false;', 'case 1:frame_published=false;pending=false;',1)
needle='cp_write(0x22,4);for(unsigned i=0;i<CP_FRAME_BYTES;i++)memory[FRAME+i]=cp_read(0x24);'
assert needle in s
s=s.replace(needle,'''for(unsigned row=0;row<192;row++){memory[0xb200+row*2]=32;memory[0xb201+row*2]=0;}
   cp_write(0x22,4);
   for(unsigned i=0;i<CP_FRAME_BYTES;i++){
    uint8_t value=cp_read(0x24);unsigned row=(i%6144)/32,col=i%32,meta=0xb200+row*2;
    if(!frame_published||memory[FRAME+i]!=value){
     unsigned first=memory[meta],last=memory[meta+1];
     if(col<first)memory[meta]=col;
     if(col+1>last)memory[meta+1]=col+1;
    }
    memory[FRAME+i]=value;
   }
   for(unsigned row=0;row<192;row++){
    unsigned meta=0xb200+row*2,first=memory[meta],end=memory[meta+1];
    memory[meta+1]=end?end-first:0;
   }
   frame_published=true;''',1)
s=s.replace(' case 5:\n', ' case 5:\n  frame_published=false;\n',1)
s=s.replace('  started=false;break;', '  started=false;frame_published=false;break;',1);p.write_text(s)
p=Path('tools/generate_picocart_client.py');s=p.read_text();anchor="a=s.index('select:\\n');b=s.index('wait_idle:',a)";assert anchor in s
insert='''# Copy bitmap and attributes per changed physical scanline span.
old_copy="""    ld hl,08000h
    ld de,04000h
    ld bc,6144
    ldir
    ld hl,09800h
    ld de,06000h
    ld bc,6144
    ldir"""
s=s.replace(old_copy,'    call copy_frame',1)
s=s.replace('select:\\n',"""copy_frame:
    ld a,(0b107h)
    and 1
    jr nz,copy_spans
"""+old_copy+"""
    ret
copy_spans:
    ld ix,0b200h
    ld hl,08000h
    ld de,04000h
    ld a,192
    ld (rows_left),a
copy_span_row:
    push hl
    push de
    ld c,(ix+1)
    ld b,0
    ld a,c
    or a
    jr z,copy_span_next
    ld a,(ix+0)
    add a,l
    ld l,a
    ld e,a
    push bc
    ldir
    pop bc
    or a
    sbc hl,bc
    ex de,hl
    or a
    sbc hl,bc
    ld a,h
    add a,020h
    ld h,a
    ex de,hl
    ld a,h
    add a,018h
    ld h,a
    ldir
copy_span_next:
    pop de
    pop hl
    ld bc,32
    add hl,bc
    ex de,hl
    add hl,bc
    ex de,hl
    inc ix
    inc ix
    ld a,(rows_left)
    dec a
    ld (rows_left),a
    jp nz,copy_span_row
    ret
rows_left: db 0
select:
""",1)
'''
# Must insert after transport helper replacement, else its slice deletes copy_frame.
anchor2="s=s.replace('wait_loop:\\n    call data_read'";i=s.index(anchor2);s=s[:i]+insert+s[i:];p.write_text(s)
