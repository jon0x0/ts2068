from pathlib import Path
p=Path('modules/terrain_flight/terrain.c');s=p.read_text();s=s.replace('#ifdef CP_DESKTOP\n#include <time.h>', '#ifdef AC_MODULE_BUILD\n#include "accelerator_v2.h"\nextern const ac_services *ac_runtime;\nstatic uint32_t profile_us(void){return ac_runtime->micros();}\n#elif defined(CP_DESKTOP)\n#include <time.h>',1)
s=s.replace(' }else{\n float cs=',' }else{\n#ifndef AC_MESH_ONLY\n float cs=',1)
s=s.replace(' } /* ray marcher */','#endif /* AC_MESH_ONLY */\n } /* ray marcher */',1);p.write_text(s)
