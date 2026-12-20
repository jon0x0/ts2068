#pragma once
/* One source for complete target file / staging capacity, including envelope. */
#ifdef CP_VIDEO_STREAM
#define AC_MODULE_FILE_MAX 69632u
#else
#define AC_MODULE_FILE_MAX 32768u
#endif
#define AC_MODULE_RAM_MAX (208u*1024u)
#define AC_ADVISORY_RUN_US 2000u
