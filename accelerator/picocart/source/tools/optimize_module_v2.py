from pathlib import Path
p=Path('firmware/accelerator_v2.h');s=p.read_text().replace('(*max_f)(float,float);','(*max_f)(float,float);\n float (*ceil_f)(float);');p.write_text(s)
p=Path('modules/module_v2_support.c');s=p.read_text()+'\nfloat ceilf(float x){return ac_runtime->ceil_f(x);}\n';p.write_text(s)
p=Path('modules/terrain_flight/terrain.c');s=p.read_text();i=s.index('#ifdef CP_PROFILE_HUD');s=s[:i]+'''#ifdef AC_MODULE_BUILD
#define fabsf __builtin_fabsf
#define floorf __builtin_floorf
#define ceilf __builtin_ceilf
#define fminf __builtin_fminf
#define fmaxf __builtin_fmaxf
#define sqrtf __builtin_sqrtf
#endif
''' +s[i:];p.write_text(s)
