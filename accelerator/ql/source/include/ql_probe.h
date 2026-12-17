#pragma once
#include "accelerator_v2.h"
/* Application packet v1. Byte 0 belongs to the PicoCart keys transport. */
enum { QL_STATUS=0, QL_ROM_BEGIN=1, QL_ROM_DATA=2, QL_RESET=3,
       QL_RUN=4, QL_MONO=5, QL_COLOUR=6, QL_PEEK=7 };
enum { QL_OK=0, QL_BAD_PACKET=1, QL_NOT_READY=2, QL_BAD_RANGE=3 };
void entry(const ac_services *, ac_call *);
