#include "module_abi.h"
void entry(const mb_services *api,mb_call *call){
 api->step(call->keys,call->dt_ms);
 api->render(call->frame,4);
}
