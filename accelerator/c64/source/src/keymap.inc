/* Keyboard mapping adapted from Andre Weissflog chips (zlib/libpng). */
static void _c64_init_key_map(fast_machine* sys) {
    /*
        http://sta.c64.org/cbm64kbdlay.html
        http://sta.c64.org/cbm64petkey.html
    */
    kbd_init(&sys->kbd, 1);

    const char* keymap =
        // no shift
        "        "
        "3WA4ZSE "
        "5RD6CFTX"
        "7YG8BHUV"
        "9IJ0MKON"
        "+PL-.:@,"
        "~*;  = /"  // ~ is actually the British Pound sign
        "1  2  Q "

        // shift
        "        "
        "#wa$zse "
        "%rd&cftx"
        "'yg(bhuv"
        ")ij0mkon"
        " pl >[ <"
        "$ ]    ?"
        "!  \"  q ";
    CHIPS_ASSERT(strlen(keymap) == 128);
    // shift is column 7, line 1
    kbd_register_modifier(&sys->kbd, 0, 7, 1);
    // ctrl is column 2, line 7
    kbd_register_modifier(&sys->kbd, 1, 2, 7);
    for (int shift = 0; shift < 2; shift++) {
        for (int column = 0; column < 8; column++) {
            for (int line = 0; line < 8; line++) {
                int c = keymap[shift*64 + line*8 + column];
                if (c != 0x20) {
                    kbd_register_key(&sys->kbd, c, column, line, shift?(1<<0):0);
                }
            }
        }
    }

    // special keys
    kbd_register_key(&sys->kbd, C64_KEY_SPACE   , 4, 7, 0);    // space
    kbd_register_key(&sys->kbd, C64_KEY_CSRLEFT , 2, 0, 1);    // cursor left (shift+cursor right)
    kbd_register_key(&sys->kbd, C64_KEY_CSRRIGHT, 2, 0, 0);    // cursor right
    kbd_register_key(&sys->kbd, C64_KEY_CSRDOWN , 7, 0, 0);    // cursor down
    kbd_register_key(&sys->kbd, C64_KEY_CSRUP   , 7, 0, 1);    // cursor up (shift+cursor down)
    kbd_register_key(&sys->kbd, C64_KEY_DEL     , 0, 0, 0);    // delete
    kbd_register_key(&sys->kbd, C64_KEY_INST    , 0, 0, 1);    // inst (shift+del)
    kbd_register_key(&sys->kbd, C64_KEY_HOME    , 3, 6, 0);    // home
    kbd_register_key(&sys->kbd, C64_KEY_CLR     , 3, 6, 1);    // clear (shift+home)
    kbd_register_key(&sys->kbd, C64_KEY_RETURN  , 1, 0, 0);    // return
    kbd_register_key(&sys->kbd, C64_KEY_CTRL    , 2, 7, 0);    // ctrl
    kbd_register_key(&sys->kbd, C64_KEY_CBM     , 5, 7, 0);    // C= commodore key
    kbd_register_key(&sys->kbd, C64_KEY_RESTORE , 0, 8, 0);    // restore (connected to the NMI line)
    kbd_register_key(&sys->kbd, C64_KEY_STOP    , 7, 7, 0);    // run stop
    kbd_register_key(&sys->kbd, C64_KEY_RUN     , 7, 7, 1);    // run (shift+run stop)
    kbd_register_key(&sys->kbd, C64_KEY_LEFT    , 1, 7, 0);    // left arrow symbol
    kbd_register_key(&sys->kbd, C64_KEY_F1      , 4, 0, 0);    // F1
    kbd_register_key(&sys->kbd, C64_KEY_F2      , 4, 0, 1);    // F2
    kbd_register_key(&sys->kbd, C64_KEY_F3      , 5, 0, 0);    // F3
    kbd_register_key(&sys->kbd, C64_KEY_F4      , 5, 0, 1);    // F4
    kbd_register_key(&sys->kbd, C64_KEY_F5      , 6, 0, 0);    // F5
    kbd_register_key(&sys->kbd, C64_KEY_F6      , 6, 0, 1);    // F6
    kbd_register_key(&sys->kbd, C64_KEY_F7      , 3, 0, 0);    // F7
    kbd_register_key(&sys->kbd, C64_KEY_F8      , 3, 0, 1);    // F8
}

static void c64_key_down(fast_machine *m,int key){if(key==C64_KEY_RESTORE)fast_nmi();else kbd_key_down(&m->kbd,key);}
static void c64_key_up(fast_machine *m,int key){if(key!=C64_KEY_RESTORE)kbd_key_up(&m->kbd,key);}
