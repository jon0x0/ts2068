#include "module_abi.h"
/* Requires ACC_TERRAIN_MESH (32) as well as ECM and flight services. */
void entry(const mb_services *api,mb_call *call){
 api->step(call->keys,call->dt_ms);
 api->render(call->frame,3);
}
